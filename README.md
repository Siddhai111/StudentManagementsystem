# Student Management System (C Project)

A menu-driven, login-protected console application in C for a small
education institute that manages student registration, fee payment,
course allocation, and result declaration — with all data persisted
to disk between runs.

## Problem Statement

The institute registers students with:
- `ID`
- `NAME`
- `Fees`

Once fees are paid, a student is allotted to one course:
`DS`, `AI`, `ML`, or `Web`. After course delivery, a result is
declared: `Excellent`, `Good`, or `Fail`.

## Data Structures

| Struct    | Purpose                                             |
|-----------|------------------------------------------------------|
| `Student` | id, name, fees, feesPaid flag, course, result        |
| `User`    | username, hashed password (for login authentication) |

Records are stored as flat binary files acting as a simple
"database":

- `students.dat` — all student records (created on first registration)
- `users.dat` — login credentials (auto-created on first run with a
  default account, see below)

Binary random-access I/O (`fseek`/`fread`/`fwrite`) is used so that
individual records can be updated or deleted without rewriting the
whole file where possible.

## Features

1. Register new student
2. Pay fees & allocate course (course can only be assigned once fees
   are marked paid)
3. Declare result (only allowed once a course has been allocated)
4. View all students
5. Search student by ID
6. Update student record
7. Delete student record
8. Course-wise report (students grouped by DS / AI / ML / Web)
9. Result statistics (counts of Excellent / Good / Fail / Pending)
10. Change password
0. Exit

## Authentication

On the very first run, since `users.dat` does not exist yet, a
default account is created automatically:

```
username: admin
password: admin123
```

You are prompted to log in before the main menu appears, with a
maximum of 3 attempts. Passwords are never stored in plain text —
a hash of the password is stored instead, and it is strongly
recommended you use option 10 to change the default password on
first login.

## How to Compile & Run

```bash
gcc -Wall -Wextra -o student_management student_management.c
./student_management
```

On Windows (using an IDE like Code::Blocks / Dev-C++ / Turbo C),
simply build and run the project as a normal C console application.

## Notes for Reviewers / Teacher

- All data is persistent: closing and reopening the program retains
  every student record because everything is written to
  `students.dat` / `users.dat` on disk, not kept only in memory.
- `students.dat` and `users.dat` are runtime-generated data files and
  are intentionally **not** committed to this repository — they are
  created automatically the first time the program is run.
- Input validation is enforced for course names and result values.
- Fee payment and course allocation are combined into a single
  operation, as required by the problem statement ("while the fees
  gets paid, the student will be allotted to a course").

## Possible Future Enhancements

- Replace the simple hash with a cryptographic hash (e.g. SHA-256)
  and add salting for stronger password security.
- Support multiple admin/teacher accounts with role-based access.
- Export reports to CSV for use in spreadsheets.
- Add student self-login to view their own result.

#cd "D:\PROJECTS\student management system" ; .\student_management.exe