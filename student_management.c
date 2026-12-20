/* ==========================================================================
   STUDENT MANAGEMENT SYSTEM  (Problem Based Learning Project)
   --------------------------------------------------------------------------
   Description:
      A menu driven, authenticated, file based (persistent) console
      application in C to manage:
          - Student registration (ID, Name, Fees)
          - Fee payment + Course allocation (DS / AI / ML / Web)
          - Result declaration (Excellent / Good / Fail)
          - CRUD operations, search, reports and statistics

   Persistence:
      Two binary files are used as the "database":
          students.dat  -> array of struct Student records
          users.dat     -> array of struct User records (login credentials)

   Data Structures used:
      struct Student  -> holds all information of one student (a record)
      struct User     -> holds username & a hashed password for login

      The students.dat file effectively behaves like an array/table of
      structs stored on disk -> a simple flat-file "database", which is
      a common and adequate data structure for this scale of problem.

   Security note (Additional thought incorporated):
      Passwords are never stored in plain text. A simple polynomial
      rolling hash (djb2 style) is used to hash the password before
      storing it in users.dat, and the same hash is compared at login
      time. This demonstrates the *concept* of not storing plaintext
      credentials (for production systems a cryptographic hash like
      SHA-256 with salting should be used instead).

   Author : <Student Name>
   Class  : <Class / Roll No>
   ========================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------------------------- CONSTANTS -------------------------------- */
#define STUDENT_FILE   "students.dat"
#define USER_FILE      "users.dat"

#define NAME_LEN       50
#define COURSE_LEN     10
#define RESULT_LEN     15
#define UNAME_LEN      30
#define MAX_LOGIN_TRY  3

/* ---------------------------- DATA STRUCTURES --------------------------- */

typedef struct {
    int    id;                     /* Unique Student ID                */
    char   name[NAME_LEN];         /* Student Name                     */
    float  fees;                   /* Fees amount                      */
    int    feesPaid;               /* 0 = Not Paid , 1 = Paid          */
    char   course[COURSE_LEN];     /* DS / AI / ML / Web / NONE        */
    char   result[RESULT_LEN];     /* Excellent / Good / Fail / Pending*/
} Student;

typedef struct {
    char          username[UNAME_LEN];
    unsigned long passHash;        /* hashed password, not plain text  */
} User;

/* ------------------------- FUNCTION PROTOTYPES -------------------------- */

/* Authentication */
unsigned long simpleHash(const char *str);
void          ensureDefaultUser(void);
int           login(void);
void          changePassword(char *currentUser);

/* Utility / validation */
int  strCaseCmp(const char *a, const char *b);
int  isValidCourseName(const char *course);
int  isValidResultName(const char *result);
void toUpperCourse(char *course);
void flushInputBuffer(void);
int  studentExists(int id);
long getRecordOffset(int id, Student *outStudent);

/* Core features (menu options) */
void addStudent(void);
void payFeesAndAllocateCourse(void);
void declareResult(void);
void viewAllStudents(void);
void searchStudentById(void);
void updateStudent(void);
void deleteStudent(void);
void courseWiseReport(void);
void resultStatistics(void);

/* Display helpers */
void printStudentHeader(void);
void printStudentRow(Student s);
void pause_screen(void);

/* ============================== MAIN ==================================== */

int main(void) {
    ensureDefaultUser();

    printf("=======================================================\n");
    printf("      STUDENT MANAGEMENT SYSTEM - LOGIN REQUIRED        \n");
    printf("=======================================================\n");

    if (!login()) {
        printf("\nToo many failed attempts. Exiting program.\n");
        return 0;
    }

    int choice;
    do {
        printf("\n=========== STUDENT MANAGEMENT SYSTEM MENU ===========\n");
        printf(" 1. Register New Student\n");
        printf(" 2. Pay Fees & Allocate Course\n");
        printf(" 3. Declare Result\n");
        printf(" 4. View All Students\n");
        printf(" 5. Search Student by ID\n");
        printf(" 6. Update Student Record\n");
        printf(" 7. Delete Student Record\n");
        printf(" 8. Course-wise Report\n");
        printf(" 9. Result Statistics\n");
        printf("10. Change Password\n");
        printf(" 0. Exit\n");
        printf("=======================================================\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            flushInputBuffer();
            choice = -1;
        }

        switch (choice) {
            case 1:  addStudent();               break;
            case 2:  payFeesAndAllocateCourse();  break;
            case 3:  declareResult();             break;
            case 4:  viewAllStudents();           break;
            case 5:  searchStudentById();         break;
            case 6:  updateStudent();             break;
            case 7:  deleteStudent();             break;
            case 8:  courseWiseReport();          break;
            case 9:  resultStatistics();          break;
            case 10: changePassword(NULL);        break;
            case 0:  printf("\nThank you. Exiting Student Management System.\n"); break;
            default: printf("\nInvalid choice! Please try again.\n");
        }
    } while (choice != 0);

    return 0;
}

/* ========================================================================
   AUTHENTICATION SECTION
   ======================================================================== */

/* A simple djb2-style hash function used to avoid storing plaintext
   passwords on disk. */
unsigned long simpleHash(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++) != '\0') {
        hash = ((hash << 5) + hash) + (unsigned long)c; /* hash*33 + c */
    }
    return hash;
}

/* If users.dat does not exist (first run), create a default
   admin account: username = admin , password = admin123 */
void ensureDefaultUser(void) {
    FILE *fp = fopen(USER_FILE, "rb");
    if (fp != NULL) {
        fclose(fp);
        return; /* user file already exists */
    }

    User defaultUser;
    strcpy(defaultUser.username, "admin");
    defaultUser.passHash = simpleHash("admin123");

    fp = fopen(USER_FILE, "wb");
    if (fp == NULL) {
        printf("Fatal Error: could not create user credential file.\n");
        exit(1);
    }
    fwrite(&defaultUser, sizeof(User), 1, fp);
    fclose(fp);

    printf("[First Run] Default credentials created -> username: admin , password: admin123\n");
    printf("[Security Tip] Please login and change the password immediately.\n");
}

/* Prompts for username & password, validates against users.dat.
   Returns 1 on success, 0 if attempts exhausted. */
int login(void) {
    char uname[UNAME_LEN], pass[UNAME_LEN];
    int attempts = 0;

    while (attempts < MAX_LOGIN_TRY) {
        printf("\nUsername: ");
        scanf("%29s", uname);
        printf("Password: ");
        scanf("%29s", pass);

        unsigned long enteredHash = simpleHash(pass);

        FILE *fp = fopen(USER_FILE, "rb");
        if (fp == NULL) {
            printf("Error: user database missing.\n");
            return 0;
        }

        User u;
        int found = 0;
        while (fread(&u, sizeof(User), 1, fp) == 1) {
            if (strcmp(u.username, uname) == 0 && u.passHash == enteredHash) {
                found = 1;
                break;
            }
        }
        fclose(fp);

        if (found) {
            printf("\nLogin successful! Welcome, %s.\n", uname);
            return 1;
        } else {
            attempts++;
            printf("Invalid username or password. Attempts left: %d\n",
                   MAX_LOGIN_TRY - attempts);
        }
    }
    return 0;
}

/* Allows the logged-in user to change their password */
void changePassword(char *currentUser) {
    char uname[UNAME_LEN], oldPass[UNAME_LEN], newPass[UNAME_LEN];
    (void)currentUser; /* not strictly required, kept for extensibility */

    printf("\n--- Change Password ---\n");
    printf("Enter username: ");
    scanf("%29s", uname);
    printf("Enter current password: ");
    scanf("%29s", oldPass);

    FILE *fp = fopen(USER_FILE, "rb+");
    if (fp == NULL) {
        printf("Error: user database missing.\n");
        return;
    }

    User u;
    long pos;
    int found = 0;
    unsigned long oldHash = simpleHash(oldPass);

    while (fread(&u, sizeof(User), 1, fp) == 1) {
        if (strcmp(u.username, uname) == 0 && u.passHash == oldHash) {
            found = 1;
            break;
        }
    }

    if (!found) {
        printf("Authentication failed. Password not changed.\n");
        fclose(fp);
        return;
    }

    printf("Enter new password: ");
    scanf("%29s", newPass);
    u.passHash = simpleHash(newPass);

    pos = ftell(fp) - (long)sizeof(User);
    fseek(fp, pos, SEEK_SET);
    fwrite(&u, sizeof(User), 1, fp);
    fclose(fp);

    printf("Password changed successfully.\n");
}

/* ========================================================================
   UTILITY / VALIDATION FUNCTIONS
   ======================================================================== */

int strCaseCmp(const char *a, const char *b) {
    while (*a && *b) {
        int diff = tolower((unsigned char)*a) - tolower((unsigned char)*b);
        if (diff != 0) return diff;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

int isValidCourseName(const char *course) {
    const char *valid[] = {"DS", "AI", "ML", "Web"};
    for (int i = 0; i < 4; i++) {
        if (strCaseCmp(course, valid[i]) == 0) return 1;
    }
    return 0;
}

int isValidResultName(const char *result) {
    const char *valid[] = {"Excellent", "Good", "Fail"};
    for (int i = 0; i < 3; i++) {
        if (strCaseCmp(result, valid[i]) == 0) return 1;
    }
    return 0;
}

/* Normalizes course text to the canonical stored form, e.g. "ds" -> "DS" */
void toUpperCourse(char *course) {
    const char *valid[] = {"DS", "AI", "ML", "Web"};
    for (int i = 0; i < 4; i++) {
        if (strCaseCmp(course, valid[i]) == 0) {
            strcpy(course, valid[i]);
            return;
        }
    }
}

void flushInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { /* discard */ }
}

/* Returns 1 if a student with given ID already exists */
int studentExists(int id) {
    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL) return 0;

    Student s;
    while (fread(&s, sizeof(Student), 1, fp) == 1) {
        if (s.id == id) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

/* Finds byte offset of record with given id inside students.dat.
   Copies the record into *outStudent if found.
   Returns offset (>=0) if found, -1 if not found. */
long getRecordOffset(int id, Student *outStudent) {
    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL) return -1;

    Student s;
    long offset = 0;
    while (fread(&s, sizeof(Student), 1, fp) == 1) {
        if (s.id == id) {
            if (outStudent) *outStudent = s;
            fclose(fp);
            return offset;
        }
        offset += (long)sizeof(Student);
    }
    fclose(fp);
    return -1;
}

/* ========================================================================
   CORE FEATURES
   ======================================================================== */

void addStudent(void) {
    Student s;
    printf("\n--- Register New Student ---\n");

    printf("Enter Student ID: ");
    scanf("%d", &s.id);

    if (studentExists(s.id)) {
        printf("Error: A student with ID %d already exists.\n", s.id);
        return;
    }

    printf("Enter Student Name: ");
    scanf(" %49[^\n]", s.name);

    printf("Enter Fees Amount: ");
    scanf("%f", &s.fees);

    /* At registration, fees is defined but not yet marked as paid.
       Course allocation only happens once fees is actually paid
       (see payFeesAndAllocateCourse). */
    s.feesPaid = 0;
    strcpy(s.course, "NONE");
    strcpy(s.result, "Pending");

    FILE *fp = fopen(STUDENT_FILE, "ab");
    if (fp == NULL) {
        printf("Error: could not open student database.\n");
        return;
    }
    fwrite(&s, sizeof(Student), 1, fp);
    fclose(fp);

    printf("Student registered successfully with ID %d.\n", s.id);
}

void payFeesAndAllocateCourse(void) {
    int id;
    printf("\n--- Pay Fees & Allocate Course ---\n");
    printf("Enter Student ID: ");
    scanf("%d", &id);

    Student s;
    long offset = getRecordOffset(id, &s);

    if (offset == -1) {
        printf("Error: No student found with ID %d.\n", id);
        return;
    }

    if (s.feesPaid) {
        printf("Fees already paid for this student. Current course: %s\n", s.course);
        return;
    }

    printf("Fees due for %s: %.2f\n", s.name, s.fees);
    printf("Confirm fee payment of %.2f? (1 = Yes, 0 = No): ", s.fees);
    int confirm;
    scanf("%d", &confirm);
    if (confirm != 1) {
        printf("Fee payment cancelled.\n");
        return;
    }

    char course[COURSE_LEN];
    printf("Choose Course to allocate [DS / AI / ML / Web]: ");
    scanf("%9s", course);

    if (!isValidCourseName(course)) {
        printf("Invalid course. Allowed values: DS, AI, ML, Web.\n");
        return;
    }
    toUpperCourse(course);

    s.feesPaid = 1;
    strcpy(s.course, course);
    strcpy(s.result, "Pending");

    FILE *fp = fopen(STUDENT_FILE, "rb+");
    if (fp == NULL) {
        printf("Error: could not open student database.\n");
        return;
    }
    fseek(fp, offset, SEEK_SET);
    fwrite(&s, sizeof(Student), 1, fp);
    fclose(fp);

    printf("Fees marked as PAID. Student allocated to course: %s\n", s.course);
}

void declareResult(void) {
    int id;
    printf("\n--- Declare Result ---\n");
    printf("Enter Student ID: ");
    scanf("%d", &id);

    Student s;
    long offset = getRecordOffset(id, &s);

    if (offset == -1) {
        printf("Error: No student found with ID %d.\n", id);
        return;
    }

    if (!s.feesPaid || strcmp(s.course, "NONE") == 0) {
        printf("Error: Cannot declare result. Student has not been allocated a course yet.\n");
        return;
    }

    char result[RESULT_LEN];
    printf("Student: %s | Course: %s\n", s.name, s.course);
    printf("Enter Result [Excellent / Good / Fail]: ");
    scanf("%14s", result);

    if (!isValidResultName(result)) {
        printf("Invalid result. Allowed values: Excellent, Good, Fail.\n");
        return;
    }

    /* normalize capitalization */
    result[0] = toupper((unsigned char)result[0]);
    for (int i = 1; result[i]; i++) result[i] = tolower((unsigned char)result[i]);
    strcpy(s.result, result);

    FILE *fp = fopen(STUDENT_FILE, "rb+");
    if (fp == NULL) {
        printf("Error: could not open student database.\n");
        return;
    }
    fseek(fp, offset, SEEK_SET);
    fwrite(&s, sizeof(Student), 1, fp);
    fclose(fp);

    printf("Result declared successfully: %s -> %s\n", s.name, s.result);
}

void printStudentHeader(void) {
    printf("\n%-6s %-20s %-10s %-10s %-8s %-10s\n",
           "ID", "Name", "Fees", "FeesPaid", "Course", "Result");
    printf("---------------------------------------------------------------\n");
}

void printStudentRow(Student s) {
    printf("%-6d %-20s %-10.2f %-10s %-8s %-10s\n",
           s.id, s.name, s.fees,
           s.feesPaid ? "Yes" : "No",
           s.course, s.result);
}

void viewAllStudents(void) {
    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL) {
        printf("\nNo student records found.\n");
        return;
    }

    Student s;
    int count = 0;
    printf("\n--- All Registered Students ---\n");
    printStudentHeader();
    while (fread(&s, sizeof(Student), 1, fp) == 1) {
        printStudentRow(s);
        count++;
    }
    fclose(fp);

    if (count == 0) printf("(No records to display)\n");
    else printf("---------------------------------------------------------------\n"
                "Total Students: %d\n", count);
}

void searchStudentById(void) {
    int id;
    printf("\n--- Search Student by ID ---\n");
    printf("Enter Student ID: ");
    scanf("%d", &id);

    Student s;
    if (getRecordOffset(id, &s) == -1) {
        printf("No student found with ID %d.\n", id);
        return;
    }

    printStudentHeader();
    printStudentRow(s);
}

void updateStudent(void) {
    int id;
    printf("\n--- Update Student Record ---\n");
    printf("Enter Student ID to update: ");
    scanf("%d", &id);

    Student s;
    long offset = getRecordOffset(id, &s);
    if (offset == -1) {
        printf("No student found with ID %d.\n", id);
        return;
    }

    printf("Current Name: %s\n", s.name);
    printf("Enter new Name (or 0 to keep unchanged): ");
    char buffer[NAME_LEN];
    scanf(" %49[^\n]", buffer);
    if (strcmp(buffer, "0") != 0) {
        strcpy(s.name, buffer);
    }

    printf("Current Fees: %.2f\n", s.fees);
    printf("Enter new Fees (or -1 to keep unchanged): ");
    float newFees;
    scanf("%f", &newFees);
    if (newFees >= 0) {
        s.fees = newFees;
    }

    FILE *fp = fopen(STUDENT_FILE, "rb+");
    if (fp == NULL) {
        printf("Error: could not open student database.\n");
        return;
    }
    fseek(fp, offset, SEEK_SET);
    fwrite(&s, sizeof(Student), 1, fp);
    fclose(fp);

    printf("Student record updated successfully.\n");
}

void deleteStudent(void) {
    int id;
    printf("\n--- Delete Student Record ---\n");
    printf("Enter Student ID to delete: ");
    scanf("%d", &id);

    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL) {
        printf("No student records found.\n");
        return;
    }

    FILE *temp = fopen("temp.dat", "wb");
    if (temp == NULL) {
        printf("Error: could not create temporary file.\n");
        fclose(fp);
        return;
    }

    Student s;
    int found = 0;
    while (fread(&s, sizeof(Student), 1, fp) == 1) {
        if (s.id == id) {
            found = 1;      /* skip writing this record -> effectively deletes it */
            continue;
        }
        fwrite(&s, sizeof(Student), 1, temp);
    }
    fclose(fp);
    fclose(temp);

    remove(STUDENT_FILE);
    rename("temp.dat", STUDENT_FILE);

    if (found) printf("Student with ID %d deleted successfully.\n", id);
    else       printf("No student found with ID %d.\n", id);
}

void courseWiseReport(void) {
    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL) {
        printf("\nNo student records found.\n");
        return;
    }

    const char *courses[] = {"DS", "AI", "ML", "Web"};
    int countArr[4] = {0, 0, 0, 0};

    Student s;
    printf("\n--- Course-wise Report ---\n");

    for (int i = 0; i < 4; i++) {
        rewind(fp);
        printf("\nCourse: %s\n", courses[i]);
        printStudentHeader();
        int found = 0;
        while (fread(&s, sizeof(Student), 1, fp) == 1) {
            if (strcmp(s.course, courses[i]) == 0) {
                printStudentRow(s);
                countArr[i]++;
                found = 1;
            }
        }
        if (!found) printf("(No students enrolled)\n");
    }
    fclose(fp);

    printf("\nSummary:\n");
    for (int i = 0; i < 4; i++) {
        printf("  %-5s : %d student(s)\n", courses[i], countArr[i]);
    }
}

void resultStatistics(void) {
    FILE *fp = fopen(STUDENT_FILE, "rb");
    if (fp == NULL) {
        printf("\nNo student records found.\n");
        return;
    }

    int excellent = 0, good = 0, fail = 0, pending = 0, total = 0;
    Student s;

    while (fread(&s, sizeof(Student), 1, fp) == 1) {
        total++;
        if (strcmp(s.result, "Excellent") == 0)      excellent++;
        else if (strcmp(s.result, "Good") == 0)      good++;
        else if (strcmp(s.result, "Fail") == 0)      fail++;
        else                                          pending++;
    }
    fclose(fp);

    printf("\n--- Result Statistics ---\n");
    printf("Total Students   : %d\n", total);
    printf("Excellent        : %d\n", excellent);
    printf("Good             : %d\n", good);
    printf("Fail             : %d\n", fail);
    printf("Result Pending   : %d\n", pending);
}
