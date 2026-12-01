
const rollInput = document.getElementById("roll");
const nameInput = document.getElementById("name");
const marksInput = document.getElementById("marks");

const tableBody = document.querySelector("tbody");
const addButton = document.getElementById("addButton");
const cancelButton = document.getElementById("cancelButton");
const searchInput = document.getElementById("searchInput");
const sortSelect = document.getElementById("sortSelect");
const exportButton = document.getElementById("exportButton");

const totalStudentsElement = document.getElementById("totalStudents");
const averageMarksElement = document.getElementById("averageMarks");
const highestMarksElement = document.getElementById("highestMarks");

const formTitle = document.getElementById("formTitle");

let students = [];
let editingRoll = null;


// Load students
async function loadStudents() {
    try {
        const response = await fetch("/api/students");

        if (!response.ok) {
            throw new Error("Failed to load students");
        }

        students = await response.json();

        updateStatistics();
        applyFilters();

    } catch (error) {
        alert("Unable to load students.");
    }
}


// Display students
function displayStudents(data) {
    tableBody.innerHTML = "";

    data.forEach(student => {
        const row = document.createElement("tr");

        const rollCell = document.createElement("td");
        rollCell.textContent = student.roll;

        const nameCell = document.createElement("td");
        nameCell.textContent = student.name;

        const marksCell = document.createElement("td");
        marksCell.textContent = student.marks;

        const actionCell = document.createElement("td");

        const editButton = document.createElement("button");
        editButton.textContent = "Edit";
        editButton.className = "edit-btn";
        editButton.onclick = () => editStudent(student);

        const deleteButton = document.createElement("button");
        deleteButton.textContent = "Delete";
        deleteButton.className = "delete-btn";
        deleteButton.onclick = () => deleteStudent(student.roll);

        actionCell.appendChild(editButton);
        actionCell.appendChild(deleteButton);

        row.appendChild(rollCell);
        row.appendChild(nameCell);
        row.appendChild(marksCell);
        row.appendChild(actionCell);

        tableBody.appendChild(row);
    });
}


// Dashboard statistics
function updateStatistics() {
    totalStudentsElement.textContent = students.length;

    if (students.length === 0) {
        averageMarksElement.textContent = "0";
        highestMarksElement.textContent = "0";
        return;
    }

    const totalMarks = students.reduce(
        (sum, student) => sum + Number(student.marks), 0
    );

    const highestMarks = Math.max(
        ...students.map(student => Number(student.marks))
    );

    averageMarksElement.textContent =
        (totalMarks / students.length).toFixed(2);

    highestMarksElement.textContent = highestMarks;
}


// Add or update student
addButton.addEventListener("click", async () => {
    const roll = rollInput.value.trim();
    const name = nameInput.value.trim();
    const marks = marksInput.value.trim();

    if (!roll || !name || !marks) {
        alert("Please fill all fields.");
        return;
    }

    if (!Number.isInteger(Number(roll)) || Number(roll) <= 0) {
        alert("Please enter a valid positive roll number.");
        return;
    }

    if (!Number.isFinite(Number(marks)) ||
        Number(marks) < 0 || Number(marks) > 100) {
        alert("Marks must be between 0 and 100.");
        return;
    }

    const isEditing = editingRoll !== null;

    const student = {
        roll: Number(roll),
        name: name,
        marks: Number(marks)
    };

    try {
        let response;

        if (isEditing) {
            response = await fetch(`/api/students/${editingRoll}`, {
                method: "PUT",
                headers: {
                    "Content-Type": "application/json"
                },
                body: JSON.stringify({
                    name: student.name,
                    marks: student.marks
                })
            });
        } else {
            response = await fetch("/api/students", {
                method: "POST",
                headers: {
                    "Content-Type": "application/json"
                },
                body: JSON.stringify(student)
            });
        }

        const result = await response.json();

        if (!response.ok) {
            alert(result.message || "Operation failed.");
            return;
        }

        clearForm();
        await loadStudents();

        alert(isEditing
            ? "Student updated successfully!"
            : "Student added successfully!");

    } catch (error) {
        alert("Something went wrong.");
    }
});


// Edit student
function editStudent(student) {
    editingRoll = student.roll;

    rollInput.value = student.roll;
    nameInput.value = student.name;
    marksInput.value = student.marks;

    rollInput.disabled = true;

    addButton.textContent = "Save Changes";
    cancelButton.style.display = "inline-block";
    formTitle.textContent = "Update Student";

    document.getElementById("studentForm").scrollIntoView({
        behavior: "smooth"
    });
}


// Cancel editing
cancelButton.addEventListener("click", () => {
    clearForm();
});


// Clear form
function clearForm() {
    rollInput.value = "";
    nameInput.value = "";
    marksInput.value = "";

    rollInput.disabled = false;
    editingRoll = null;

    addButton.textContent = "Add Student";
    cancelButton.style.display = "none";
    formTitle.textContent = "Add New Student";
}


// Delete student
async function deleteStudent(roll) {
    if (!confirm("Are you sure you want to delete this student?")) {
        return;
    }

    try {
        const response = await fetch(`/api/students/${roll}`, {
            method: "DELETE"
        });

        const result = await response.json();

        if (!response.ok) {
            alert(result.message || "Delete failed.");
            return;
        }

        if (editingRoll === roll) {
            clearForm();
        }

        await loadStudents();
        alert("Student deleted successfully!");

    } catch (error) {
        alert("Unable to delete student.");
    }
}


// Search and sorting
function applyFilters() {
    let filteredStudents = [...students];

    const searchValue = searchInput.value.toLowerCase().trim();

    filteredStudents = filteredStudents.filter(student =>
        String(student.roll).includes(searchValue) ||
        student.name.toLowerCase().includes(searchValue)
    );

    const sortValue = sortSelect.value;

    if (sortValue === "rollAsc") {
        filteredStudents.sort((a, b) =>
            Number(a.roll) - Number(b.roll)
        );
    }

    else if (sortValue === "rollDesc") {
        filteredStudents.sort((a, b) =>
            Number(b.roll) - Number(a.roll)
        );
    }

    else if (sortValue === "marksAsc") {
        filteredStudents.sort((a, b) =>
            Number(a.marks) - Number(b.marks)
        );
    }

    else if (sortValue === "marksDesc") {
        filteredStudents.sort((a, b) =>
            Number(b.marks) - Number(a.marks)
        );
    }

    displayStudents(filteredStudents);
}


// Search event
searchInput.addEventListener("input", applyFilters);


// Sorting event
sortSelect.addEventListener("change", applyFilters);


// Export students to CSV
exportButton.addEventListener("click", () => {

    if (students.length === 0) {
        alert("No student records available to export.");
        return;
    }

    const headers = ["Roll Number", "Student Name", "Marks"];

    const csvRows = students.map(student => {
        const safeName = `"${String(student.name).replace(/"/g, '""')}"`;

        return [
            student.roll,
            safeName,
            student.marks
        ].join(",");
    });

    const csvContent = [
        headers.join(","),
        ...csvRows
    ].join("\r\n");

    const blob = new Blob(
        ["\uFEFF" + csvContent],
        { type: "text/csv;charset=utf-8;" }
    );

    const url = URL.createObjectURL(blob);

    const link = document.createElement("a");
    link.href = url;
    link.download = "students_records.csv";

    document.body.appendChild(link);
    link.click();

    document.body.removeChild(link);
    URL.revokeObjectURL(url);

    alert("Student records exported successfully!");
});


// Initial loading
loadStudents();
