# Student Management System

A web-based Student Management System built using C++, SQLite, HTML, CSS and JavaScript.

## Features

- Add new students
- View all student records
- Search students
- Update student details
- Delete student records
- Sort student records
- Export student data to CSV
- Dashboard with student statistics
- SQLite database for permanent storage

## Technologies Used

- C++
- HTML
- CSS
- JavaScript
- SQLite
- REST API
- Git and GitHub

## Project Structure

- server.cpp - C++ backend
- index.html - Website structure
- style.css - Website styling
- script.js - Frontend functionality
- students.db - SQLite database

## How to Run

1. Install MSYS2 UCRT64.
2. Install SQLite development libraries.
3. Open the project folder in MSYS2 UCRT64.
4. Compile the backend:

   g++ -std=c++17 server.cpp -o server.exe -lws2_32 -lsqlite3

5. Run the server:

   ./server.exe

6. Open http://localhost:8080 in your browser.

## Author

Tauseef Akram
