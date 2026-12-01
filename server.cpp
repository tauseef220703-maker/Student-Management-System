
#include "httplib.h"
#include "json.hpp"
#include <sqlite3.h>

#include <iostream>
#include <fstream>
#include <string>
#include <regex>
#include <cmath>
#include <limits>

using namespace std;
using json = nlohmann::json;

sqlite3* db = nullptr;

// Send JSON message
void sendMessage(const httplib::Request& req,
                 httplib::Response& res,
                 const string& message,
                 int status = 200) {
    json response;
    response["message"] = message;
    res.status = status;
    res.set_content(response.dump(), "application/json");
}

// Create database table
bool createTable() {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS students ("
        "roll INTEGER PRIMARY KEY,"
        "name TEXT NOT NULL,"
        "marks REAL NOT NULL CHECK(marks >= 0 AND marks <= 100)"
        ");";

    return sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK;
}

// Import old students.txt data into SQLite
void importOldData() {
    sqlite3_stmt* countStmt = nullptr;

    sqlite3_prepare_v2(
        db, "SELECT COUNT(*) FROM students;",
        -1, &countStmt, nullptr
    );

    int count = 0;

    if (sqlite3_step(countStmt) == SQLITE_ROW) {
        count = sqlite3_column_int(countStmt, 0);
    }

    sqlite3_finalize(countStmt);

    if (count > 0) return;

    ifstream file("students.txt");
    if (!file.is_open()) return;

    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "INSERT OR IGNORE INTO students (roll, name, marks) "
        "VALUES (?, ?, ?);";

    sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    string rollText, name, marksText;

    while (getline(file, rollText) &&
           getline(file, name) &&
           getline(file, marksText)) {

        try {
            int roll = stoi(rollText);
            double marks = stod(marksText);

            if (roll <= 0 || name.empty() ||
                !isfinite(marks) || marks < 0 || marks > 100) {
                continue;
            }

            sqlite3_reset(stmt);
            sqlite3_clear_bindings(stmt);

            sqlite3_bind_int(stmt, 1, roll);
            sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 3, marks);

            sqlite3_step(stmt);
        }
        catch (...) {
            continue;
        }
    }

    sqlite3_finalize(stmt);
    file.close();

    cout << "Old students.txt data imported if available." << endl;
}

// Read all students
json getStudents() {
    json students = json::array();

    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "SELECT roll, name, marks FROM students ORDER BY roll;";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return students;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        json student;

        student["roll"] = sqlite3_column_int(stmt, 0);

        const unsigned char* name = sqlite3_column_text(stmt, 1);
        student["name"] = name ? reinterpret_cast<const char*>(name) : "";

        student["marks"] = sqlite3_column_double(stmt, 2);

        students.push_back(student);
    }

    sqlite3_finalize(stmt);
    return students;
}

// Validate student name
bool validName(const string& name) {
    return !name.empty() &&
           name.length() <= 100 &&
           name.find('\n') == string::npos &&
           name.find('\r') == string::npos;
}

// Validate marks
bool validMarks(const json& data) {
    if (!data.contains("marks") || !data["marks"].is_number()) {
        return false;
    }

    double marks = data["marks"].get<double>();

    return isfinite(marks) && marks >= 0 && marks <= 100;
}

// Main function
int main() {

    if (sqlite3_open("students.db", &db) != SQLITE_OK) {
        cerr << "Database opening failed: "
             << sqlite3_errmsg(db) << endl;
        return 1;
    }

    cout << "SQLite database connected." << endl;

    if (!createTable()) {
        cerr << "Table creation failed: "
             << sqlite3_errmsg(db) << endl;
        sqlite3_close(db);
        return 1;
    }

    importOldData();

    httplib::Server server;

    // Homepage
    server.Get("/", [](const httplib::Request& req,
                       httplib::Response& res) {
        ifstream file("index.html");

        if (!file) {
            res.status = 404;
            res.set_content("index.html not found", "text/plain");
            return;
        }

        string content((istreambuf_iterator<char>(file)),
                        istreambuf_iterator<char>());

        res.set_content(content, "text/html");
    });

    // CSS
    server.Get("/style.css", [](const httplib::Request& req,
                                httplib::Response& res) {
        ifstream file("style.css");

        if (!file) {
            res.status = 404;
            return;
        }

        string content((istreambuf_iterator<char>(file)),
                        istreambuf_iterator<char>());

        res.set_content(content, "text/css");
    });

    // JavaScript
    server.Get("/script.js", [](const httplib::Request& req,
                                httplib::Response& res) {
        ifstream file("script.js");

        if (!file) {
            res.status = 404;
            return;
        }

        string content((istreambuf_iterator<char>(file)),
                        istreambuf_iterator<char>());

        res.set_content(content, "application/javascript");
    });

    // GET students
    server.Get("/api/students", [](const httplib::Request& req,
                                  httplib::Response& res) {
        res.set_content(getStudents().dump(), "application/json");
    });

    // ADD student
    server.Post("/api/students", [](const httplib::Request& req,
                                    httplib::Response& res) {
        json data;

        try {
            data = json::parse(req.body);
        }
        catch (...) {
            sendMessage(req, res, "Invalid JSON data.", 400);
            return;
        }

        if (!data.is_object() ||
            !data.contains("roll") ||
            !data["roll"].is_number_integer() ||
            !data.contains("name") ||
            !data["name"].is_string() ||
            !validMarks(data)) {
            sendMessage(req, res, "Invalid student details.", 400);
            return;
        }

        int roll = data["roll"].get<int>();
        string name = data["name"].get<string>();
        double marks = data["marks"].get<double>();

        if (roll <= 0 || !validName(name)) {
            sendMessage(req, res, "Invalid roll number or name.", 400);
            return;
        }

        sqlite3_stmt* stmt = nullptr;

        const char* sql =
            "INSERT INTO students (roll, name, marks) VALUES (?, ?, ?);";

        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

        sqlite3_bind_int(stmt, 1, roll);
        sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 3, marks);

        int result = sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        if (result == SQLITE_CONSTRAINT) {
            sendMessage(req, res, "Roll number already exists.", 409);
            return;
        }

        if (result != SQLITE_DONE) {
            sendMessage(req, res, "Unable to add student.", 500);
            return;
        }

        sendMessage(req, res, "Student added successfully.");
    });

    // UPDATE student
    server.Put(R"(/api/students/(\d+))",
        [](const httplib::Request& req, httplib::Response& res) {

        int roll = stoi(req.matches[1]);

        json data;

        try {
            data = json::parse(req.body);
        }
        catch (...) {
            sendMessage(req, res, "Invalid JSON data.", 400);
            return;
        }

        if (!data.is_object() ||
            !data.contains("name") ||
            !data["name"].is_string() ||
            !validMarks(data)) {
            sendMessage(req, res, "Invalid student details.", 400);
            return;
        }

        string name = data["name"].get<string>();
        double marks = data["marks"].get<double>();

        if (!validName(name)) {
            sendMessage(req, res, "Invalid student name.", 400);
            return;
        }

        sqlite3_stmt* stmt = nullptr;

        const char* sql =
            "UPDATE students SET name = ?, marks = ? WHERE roll = ?;";

        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 2, marks);
        sqlite3_bind_int(stmt, 3, roll);

        int result = sqlite3_step(stmt);
        int changes = sqlite3_changes(db);

        sqlite3_finalize(stmt);

        if (result != SQLITE_DONE) {
            sendMessage(req, res, "Unable to update student.", 500);
            return;
        }

        if (changes == 0) {
            sendMessage(req, res, "Student not found.", 404);
            return;
        }

        sendMessage(req, res, "Student updated successfully.");
    });

    // DELETE student
    server.Delete(R"(/api/students/(\d+))",
        [](const httplib::Request& req, httplib::Response& res) {

        int roll = stoi(req.matches[1]);

        sqlite3_stmt* stmt = nullptr;

        const char* sql = "DELETE FROM students WHERE roll = ?;";

        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, roll);

        int result = sqlite3_step(stmt);
        int changes = sqlite3_changes(db);

        sqlite3_finalize(stmt);

        if (result != SQLITE_DONE) {
            sendMessage(req, res, "Unable to delete student.", 500);
            return;
        }

        if (changes == 0) {
            sendMessage(req, res, "Student not found.", 404);
            return;
        }

        sendMessage(req, res, "Student deleted successfully.");
    });

    cout << "Student Website: http://localhost:8080" << endl;

    if (!server.listen("127.0.0.1", 8080)) {
        cerr << "Server could not start. Port 8080 may be in use." << endl;
    }

    sqlite3_close(db);
    return 0;
}
