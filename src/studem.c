
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../include/studem.h"
#include "../include/fees.h"
#include "../include/notification.h"
#include "../include/complaint.h"
#include "../include/module5.h"

#define STUDENT_FILE "data/students.dat"
#define USER_FILE "data/users.dat"

/* ------------------------------------------------
   HELPER FUNCTIONS
------------------------------------------------ */

/* Read a string safely */
static void readString(const char *prompt, char *buffer, int size)
{
    int ch;

    while (1)
    {
        printf("%s", prompt);

        if (fgets(buffer, size, stdin) == NULL)
        {
            buffer[0] = '\0';
            return;
        }

        if (strchr(buffer, '\n') == NULL)
        {
            while ((ch = getchar()) != '\n' && ch != EOF)
            {
                /* Clear remaining input */
            }
        }

        buffer[strcspn(buffer, "\n")] = '\0';

        if (strlen(buffer) > 0)
            return;

        printf("Input cannot be empty. Try again.\n");
    }
}

/* Read an integer within a specified range */
static int readInteger(const char *prompt, int min, int max)
{
    char input[30];
    char *end;
    long value;

    while (1)
    {
        printf("%s", prompt);

        if (fgets(input, sizeof(input), stdin) == NULL)
            return -1;

        value = strtol(input, &end, 10);

        if (end == input)
        {
            printf("Please enter a valid number.\n");
            continue;
        }

        while (*end == ' ' || *end == '\t' ||
               *end == '\n' || *end == '\r')
        {
            end++;
        }

        if (*end != '\0' || value < min || value > max)
        {
            printf("Enter a number between %d and %d.\n", min, max);
            continue;
        }

        return (int)value;
    }
}

/* Check administrative permission */
static int isAdmin(const User *loggedInUser)
{
    if (loggedInUser == NULL)
        return 0;

    return loggedInUser->role == TRANSPORT_ADMIN ||
           loggedInUser->role == SUPER_ADMIN;
}

static int ensureStudentDatabase(void)
{
    FILE *fp = fopen(STUDENT_FILE, "ab");
    if (fp == NULL)
    {
        printf("Unable to initialize %s. Check that the data folder is writable.\n", STUDENT_FILE);
        return 0;
    }
    return fclose(fp) == 0;
}

static void studentComplaintMenu(const User *student)
{
    int choice;
    do
    {
        printf("\n========== MY COMPLAINTS ==========\n");
        printf("1. Register Complaint\n2. View Complaint Status\n0. Back\n");
        choice = readInteger("Enter your choice: ", 0, 2);
        if (choice == 1) submitComplaint(student);
        else if (choice == 2) viewMyComplaints(student);
    } while (choice != 0);
}

/* Find an active Student login account */
static int validStudentAccount(const char *userId)
{
    FILE *fp;
    User user;

    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
        return 0;

    while (fread(&user, sizeof(User), 1, fp) == 1)
    {
        if (strcmp(user.userId, userId) == 0 &&
            user.role == STUDENT &&
            user.active == 1)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Get student name from the User database */
static void getStudentName(const char *userId, char *name)
{
    FILE *fp;
    User user;

    strcpy(name, "Unknown");

    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
        return;

    while (fread(&user, sizeof(User), 1, fp) == 1)
    {
        if (strcmp(user.userId, userId) == 0)
        {
            strcpy(name, user.name);
            break;
        }
    }

    fclose(fp);
}

/* Check whether student ID or user ID already exists */
static int studentExists(const char *studentId, const char *userId)
{
    FILE *fp;
    Student student;

    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
        return 0;

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        if (strcmp(student.studentId, studentId) == 0 ||
            strcmp(student.userId, userId) == 0)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Display one student record */
static void displayStudent(const Student *student)
{
    char name[MAX_NAME];

    getStudentName(student->userId, name);

    printf("\n-----------------------------------\n");
    printf("Student ID : %s\n", student->studentId);
    printf("User ID    : %s\n", student->userId);
    printf("Name       : %s\n", name);
    printf("Department : %s\n", student->department);
    printf("Semester   : %d\n", student->semester);
    printf("Phone      : %s\n", student->phone);
    printf("Status     : %s\n",
           student->active ? "Active" : "Inactive");
    printf("-----------------------------------\n");
}

/* ------------------------------------------------
   1. ADD STUDENT
------------------------------------------------ */

int addStudent(const User *loggedInUser)
{
    Student student;
    FILE *fp;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    if (!ensureStudentDatabase())
        return 0;

    printf("\n========== ADD STUDENT ==========\n");

    readString("Enter Student ID: ",
               student.studentId, MAX_ID);

    readString("Enter User ID: ",
               student.userId, MAX_ID);

    if (!validStudentAccount(student.userId))
    {
        printf("Error: No active Student account found for this User ID.\n");
        return 0;
    }

    if (studentExists(student.studentId, student.userId))
    {
        printf("Error: Student ID or User ID already exists.\n");
        return 0;
    }

    readString("Enter Department: ",
               student.department, MAX_NAME);

    student.semester = readInteger(
        "Enter Semester (1-8): ", 1, 8);

    if (student.semester == -1)
        return 0;

    readString("Enter Phone Number: ",
               student.phone, MAX_PHONE);

    student.active = 1;

    fp = fopen(STUDENT_FILE, "ab");

    if (fp == NULL)
    {
        printf("Error: Unable to open student database.\n");
        return 0;
    }

    if (fwrite(&student, sizeof(Student), 1, fp) != 1)
    {
        printf("Error: Unable to save student record.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("\nStudent added successfully!\n");

    return 1;
}

/* ------------------------------------------------
   2. VIEW ALL STUDENTS
------------------------------------------------ */

int viewStudents(const User *loggedInUser)
{
    FILE *fp;
    Student student;
    int count = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied.\n");
        return 0;
    }

    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
    {
        printf("No student records found.\n");
        return 0;
    }

    printf("\n========== STUDENT RECORDS ==========\n");

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        displayStudent(&student);
        count++;
    }

    if (ferror(fp))
    {
        printf("Error while reading student records.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    if (count == 0)
        printf("No student records available.\n");
    else
        printf("\nTotal Students: %d\n", count);

    return 1;
}

/* ------------------------------------------------
   3. SEARCH STUDENT
------------------------------------------------ */

int searchStudent(const User *loggedInUser)
{
    FILE *fp;
    Student student;
    char studentId[MAX_ID];

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied.\n");
        return 0;
    }

    readString("\nEnter Student ID to search: ",
               studentId, MAX_ID);

    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
    {
        printf("Student database is not initialized. Ask an administrator to add your student record.\n");
        return 0;
    }

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        if (strcmp(student.studentId, studentId) == 0)
        {
            displayStudent(&student);
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);

    printf("Student not found.\n");
    return 0;
}

/* ------------------------------------------------
   4. UPDATE STUDENT
------------------------------------------------ */

int updateStudent(const User *loggedInUser)
{
    FILE *fp;
    Student student;
    char studentId[MAX_ID];
    long position;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied.\n");
        return 0;
    }

    readString("\nEnter Student ID to update: ",
               studentId, MAX_ID);

    fp = fopen(STUDENT_FILE, "r+b");

    if (fp == NULL)
    {
        printf("Student database not found.\n");
        return 0;
    }

    while (1)
    {
        position = ftell(fp);

        if (fread(&student, sizeof(Student), 1, fp) != 1)
            break;

        if (strcmp(student.studentId, studentId) == 0)
        {
            if (!student.active)
            {
                printf("This student is inactive. Activate the record before updating.\n");
                fclose(fp);
                return 0;
            }

            printf("\nCurrent Student Details:\n");
            displayStudent(&student);

            printf("\nEnter New Details:\n");

            readString("Enter New Department: ",
                       student.department, MAX_NAME);

            student.semester = readInteger(
                "Enter New Semester (1-8): ", 1, 8);

            if (student.semester == -1)
            {
                fclose(fp);
                return 0;
            }

            readString("Enter New Phone Number: ",
                       student.phone, MAX_PHONE);

            if (fseek(fp, position, SEEK_SET) != 0 ||
                fwrite(&student, sizeof(Student), 1, fp) != 1)
            {
                printf("Error updating student record.\n");
                fclose(fp);
                return 0;
            }

            fclose(fp);

            printf("\nStudent updated successfully!\n");
            return 1;
        }
    }

    fclose(fp);

    printf("Student not found.\n");
    return 0;
}

/* ------------------------------------------------
   5. CHANGE STUDENT STATUS
------------------------------------------------ */

int changeStudentStatus(const User *loggedInUser)
{
    FILE *fp;
    Student student;
    char studentId[MAX_ID];
    long position;
    int choice;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied.\n");
        return 0;
    }

    readString("\nEnter Student ID: ",
               studentId, MAX_ID);

    fp = fopen(STUDENT_FILE, "r+b");

    if (fp == NULL)
    {
        printf("Student database not found.\n");
        return 0;
    }

    while (1)
    {
        position = ftell(fp);

        if (fread(&student, sizeof(Student), 1, fp) != 1)
            break;

        if (strcmp(student.studentId, studentId) == 0)
        {
            printf("\nStudent: %s\n", student.studentId);
            printf("Current Status: %s\n",
                   student.active ? "Active" : "Inactive");

            printf("\n1. Activate Student\n");
            printf("2. Deactivate Student\n");

            choice = readInteger("Enter choice: ", 1, 2);

            if (choice == -1)
            {
                fclose(fp);
                return 0;
            }

            student.active = (choice == 1) ? 1 : 0;

            if (fseek(fp, position, SEEK_SET) != 0 ||
                fwrite(&student, sizeof(Student), 1, fp) != 1)
            {
                printf("Error updating student status.\n");
                fclose(fp);
                return 0;
            }

            fclose(fp);

            printf("\nStudent status changed successfully!\n");
            return 1;
        }
    }

    fclose(fp);

    printf("Student not found.\n");
    return 0;
}

/* ------------------------------------------------
   6. VIEW MY STUDENT PROFILE
------------------------------------------------ */

int viewMyStudentProfile(const User *loggedInUser)
{
    FILE *fp;
    Student student;

    if (loggedInUser == NULL ||
        loggedInUser->role != STUDENT)
    {
        printf("Access denied. Student account required.\n");
        return 0;
    }

    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
    {
        printf("Student database is not initialized. Ask an administrator to add your student record.\n");
        return 0;
    }

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        if (strcmp(student.userId, loggedInUser->userId) == 0)
        {
            fclose(fp);

            if (!student.active)
            {
                printf("Your student record is inactive. Contact the administrator.\n");
                return 0;
            }

            printf("\n========== MY STUDENT PROFILE ==========\n");
            displayStudent(&student);

            return 1;
        }
    }

    fclose(fp);

    printf("No student profile linked to your account.\n");
    return 0;
}

/* ------------------------------------------------
   7. STUDENT MANAGEMENT MENU
------------------------------------------------ */

void studentManagementMenu(const User *loggedInUser)
{
    int choice;

    if (loggedInUser == NULL)
    {
        printf("Invalid user.\n");
        return;
    }

    if (!ensureStudentDatabase())
        return;

    /* Student portal delegates to the existing feature modules. */
    if (loggedInUser->role == STUDENT)
    {
        do
        {
            printf("\n========== STUDENT MENU ==========\n");
            printf("1. Manage Bus Fees\n");
            printf("2. View Notifications\n");
            printf("3. Register/View Complaints\n");
            printf("4. View Trip Status\n");
            printf("5. View My Student Profile\n");
            printf("0. Logout / Back\n");
            choice = readInteger("Enter your choice: ", 0, 5);
            switch (choice)
            {
                case 1: feesManagementMenu(loggedInUser); break;
                case 2: notificationManagementMenu(loggedInUser); break;
                case 3: studentComplaintMenu(loggedInUser); break;
                case 4: viewMyTripStatus(loggedInUser); break;
                case 5: viewMyStudentProfile(loggedInUser); break;
                case 0: break;
            }
        } while (choice != 0);
        return;
    }

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied.\n");
        return;
    }

    do
    {
        printf("\n====================================\n");
        printf("       STUDENT MANAGEMENT MENU\n");
        printf("====================================\n");

        printf("1. Add Student\n");
        printf("2. View All Students\n");
        printf("3. Search Student\n");
        printf("4. Update Student\n");
        printf("5. Activate/Deactivate Student\n");
        printf("0. Back to Main Menu\n");

        choice = readInteger("Enter your choice: ", 0, 5);

        switch (choice)
        {
            case 1:
                addStudent(loggedInUser);
                break;

            case 2:
                viewStudents(loggedInUser);
                break;

            case 3:
                searchStudent(loggedInUser);
                break;

            case 4:
                updateStudent(loggedInUser);
                break;

            case 5:
                changeStudentStatus(loggedInUser);
                break;

            case 0:
                printf("Returning to Main Menu...\n");
                break;

            default:
                printf("Invalid choice.\n");
        }

    } while (choice != 0);
}
