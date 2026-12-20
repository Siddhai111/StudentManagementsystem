# Student Management System - Total Working Flow

## 1. Project Purpose
This project is a console-based student management system built in C.
It allows an admin to:
- Register new students
- Collect fees and assign courses
- Declare results
- View, search, update, and delete student records
- Generate course-wise reports
- See result statistics
- Change login password

## 2. Main Files
- student_management.c: main source code
- students.dat: stores all student records
- users.dat: stores login user credentials

## 3. Working Flow of the Project

### Step 1: Program starts
When the program runs, it calls:
- ensureDefaultUser()

This function checks whether the login file exists.
If not, it creates a default admin user:
- username: admin
- password: admin123

This is stored in users.dat using a simple hash, so password is not saved in plain text.

### Step 2: Login process
The program calls:
- login()

The user enters:
- username
- password

The entered password is hashed and compared with the stored hash in users.dat.
If matched, login succeeds.
If not, the user gets up to 3 attempts only.

If login fails 3 times, the program exits.

### Step 3: Main menu appears
After successful login, the menu is displayed:
1. Register New Student
2. Pay Fees & Allocate Course
3. Declare Result
4. View All Students
5. Search Student by ID
6. Update Student Record
7. Delete Student Record
8. Course-wise Report
9. Result Statistics
10. Change Password
0. Exit

### Step 4: Register New Student
Option 1 calls:
- addStudent()

Flow:
- Ask for Student ID
- Check whether ID already exists
- Ask for student name
- Ask for fees
- Save record in students.dat
- Default values:
  - feesPaid = 0
  - course = "NONE"
  - result = "Pending"

This creates a new student record in the file.

### Step 5: Fee payment and course allocation
Option 2 calls:
- payFeesAndAllocateCourse()

Flow:
- Enter Student ID
- Find student record
- Check if fees are already paid
- Confirm payment
- Enter course: DS / AI / ML / Web
- Validate course
- Mark:
  - feesPaid = 1
  - course = selected course
  - result = "Pending"
- Update the student record in students.dat

So, a student becomes an active enrolled student only after payment is confirmed.

### Step 6: Result declaration
Option 3 calls:
- declareResult()

Flow:
- Enter Student ID
- Check if student exists
- Ensure:
  - fees have been paid
  - course has been allocated
- Enter result:
  - Excellent
  - Good
  - Fail
- Validate result
- Save updated result to students.dat

### Step 7: View all students
Option 4 calls:
- viewAllStudents()

Flow:
- Open students.dat
- Read all student records one by one
- Print them in a table format
- Display total student count

### Step 8: Search by ID
Option 5 calls:
- searchStudentById()

Flow:
- Ask for Student ID
- Search all records in students.dat
- If found, print that student record
- If not found, show "No student found"

### Step 9: Update record
Option 6 calls:
- updateStudent()

Flow:
- Ask for Student ID
- Load that record
- Ask for new name
- Ask for new fees
- Save updated record back to the file

Important:
- This does not allow changing course/result directly from update
- It only updates name and fees

### Step 10: Delete student
Option 7 calls:
- deleteStudent()

Flow:
- Ask for Student ID
- Open students.dat
- Create a temporary file temp.dat
- Copy all records except the selected ID
- Replace students.dat with temp.dat
- Delete the selected student

### Step 11: Course-wise report
Option 8 calls:
- courseWiseReport()

Flow:
- Open students.dat
- Read all student records
- Group by course:
  - DS
  - AI
  - ML
  - Web
- Print each course and number of students enrolled

### Step 12: Result statistics
Option 9 calls:
- resultStatistics()

Flow:
- Read all students
- Count:
  - Excellent
  - Good
  - Fail
  - Pending
- Print totals

### Step 13: Change password
Option 10 calls:
- changePassword()

Flow:
- Ask for username
- Ask for current password
- Verify with users.dat
- Ask for new password
- Save new hashed password

## 4. Data Structure Design

### Student structure
```c
typedef struct {
    int id;
    char name[50];
    float fees;
    int feesPaid;
    char course[10];
    char result[15];
} Student;