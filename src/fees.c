
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <time.h>

#include "../include/fees.h"

#define STUDENT_FILE "data/students.dat"
#define FEES_FILE "data/fees.dat"

/* ------------------------------------------------
   HELPER FUNCTIONS
------------------------------------------------ */

/* Read a non-empty string safely */
static int readString(const char *prompt, char *buffer, int size)
{
    int ch;

    while (1)
    {
        printf("%s", prompt);

        if (fgets(buffer, size, stdin) == NULL)
            return 0;

        if (strchr(buffer, '\n') == NULL)
        {
            while ((ch = getchar()) != '\n' && ch != EOF)
            {
                /* Clear remaining input */
            }
        }

        buffer[strcspn(buffer, "\n")] = '\0';

        if (strlen(buffer) > 0)
            return 1;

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

        errno = 0;
        value = strtol(input, &end, 10);

        if (end == input || errno == ERANGE)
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

/* Find an active student using Student ID */
static int findActiveStudent(const char *studentId)
{
    FILE *fp;
    Student student;

    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
        return 0;

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        if (strcmp(student.studentId, studentId) == 0 &&
            student.active == 1)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Generate unique Fee ID */
static void generateFeeId(char *feeId)
{
    FILE *fp;
    FeeRecord fee;
    int maxId = 0;
    int currentId;

    fp = fopen(FEES_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&fee, sizeof(FeeRecord), 1, fp) == 1)
        {
            if (sscanf(fee.feeId, "FEE%d", &currentId) == 1)
            {
                if (currentId > maxId)
                    maxId = currentId;
            }
        }

        fclose(fp);
    }

    sprintf(feeId, "FEE%03d", maxId + 1);
}

/* ------------------------------------------------
   1. ADD STUDENT TRANSPORT FEE
------------------------------------------------ */

int addFee(const User *loggedInUser)
{
    FeeRecord fee;
    FeeRecord existingFee;
    FILE *fp;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    printf("\n========== ADD TRANSPORT FEE ==========\n");

    if (!readString("Enter Student ID: ",
                    fee.studentId, MAX_ID))
        return 0;

    if (!findActiveStudent(fee.studentId))
    {
        printf("Error: Active student not found.\n");
        return 0;
    }

    fee.semester = readInteger(
        "Enter Semester (1-8): ", 1, 8);

    if (fee.semester == -1)
        return 0;

    if (!readString("Enter Academic Year (e.g. 2026-27): ",
                    fee.academicYear, MAX_ACADEMIC_YEAR))
        return 0;

    if (strlen(fee.academicYear) != 7 ||
        fee.academicYear[4] != '-')
    {
        printf("Invalid academic year format. Use YYYY-YY.\n");
        return 0;
    }

    {
        int startYear, endYear;

        if (sscanf(fee.academicYear, "%4d-%2d",
                   &startYear, &endYear) != 2 ||
            startYear < 2000 || startYear > 9999 ||
            endYear != (startYear + 1) % 100)
        {
            printf("Invalid academic year.\n");
            return 0;
        }
    }

    fp = fopen(FEES_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&existingFee,
                     sizeof(FeeRecord), 1, fp) == 1)
        {
            if (strcmp(existingFee.studentId,
                       fee.studentId) == 0 &&
                existingFee.semester == fee.semester &&
                strcmp(existingFee.academicYear,
                       fee.academicYear) == 0)
            {
                fclose(fp);
                printf("Error: Fee record already exists "
                       "for this semester and academic year.\n");
                return 0;
            }
        }

        if (ferror(fp))
        {
            printf("Error reading fee database.\n");
            fclose(fp);
            return 0;
        }

        fclose(fp);
    }

    printf("Enter Transport Fee Amount (Rs.): ");

    {
        char input[50];
        char *end;
        double amount;

        if (fgets(input, sizeof(input), stdin) == NULL)
            return 0;

        amount = strtod(input, &end);

        while (*end == ' ' || *end == '\t' ||
               *end == '\n' || *end == '\r')
            end++;

        if (end == input || *end != '\0' ||
            amount <= 0)
        {
            printf("Invalid fee amount.\n");
            return 0;
        }

        fee.amount = amount;
    }

    generateFeeId(fee.feeId);

    fee.status = FEE_PENDING;
    fee.paymentDate[0] = '\0';

    fp = fopen(FEES_FILE, "ab");

    if (fp == NULL)
    {
        printf("Error: Unable to open fee database.\n");
        return 0;
    }

    if (fwrite(&fee, sizeof(FeeRecord), 1, fp) != 1)
    {
        printf("Error: Unable to save fee record.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("\nFee added successfully!\n");
    printf("Fee ID       : %s\n", fee.feeId);
    printf("Student ID   : %s\n", fee.studentId);
    printf("Semester     : %d\n", fee.semester);
    printf("Academic Year: %s\n", fee.academicYear);
    printf("Amount       : Rs. %.2f\n", fee.amount);
    printf("Status       : Pending\n");

    return 1;
}


/* ------------------------------------------------
   2. VIEW ALL FEE RECORDS
------------------------------------------------ */

int viewAllFees(const User *loggedInUser)
{
    FILE *fp;
    FeeRecord fee;
    int count = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    fp = fopen(FEES_FILE, "rb");

    if (fp == NULL)
    {
        printf("No fee records found.\n");
        return 0;
    }

    printf("\n================ ALL FEE RECORDS ================\n");

    printf("%-10s %-12s %-10s %-15s %-12s %-10s\n",
           "Fee ID", "Student ID", "Semester",
           "Academic Year", "Amount", "Status");

    printf("---------------------------------------------------------------\n");

    while (fread(&fee, sizeof(FeeRecord), 1, fp) == 1)
    {
        printf("%-10s %-12s %-10d %-15s Rs.%-9.2f %-10s\n",
               fee.feeId,
               fee.studentId,
               fee.semester,
               fee.academicYear,
               fee.amount,
               fee.status == FEE_PAID ? "Paid" : "Pending");

        count++;
    }

    if (ferror(fp))
    {
        printf("Error reading fee records.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    if (count == 0)
        printf("No fee records available.\n");
    else
        printf("\nTotal Fee Records: %d\n", count);

    return 1;
}

/* PAY STUDENT TRANSPORT FEE */
int payFee(const User *loggedInUser)
{
    FILE *fp;
    FeeRecord fee;
    Student student;
    char feeId[MAX_ID];
    char studentId[MAX_ID] = "";
    long position;
    int found = 0;

    if (loggedInUser == NULL ||
        loggedInUser->role != STUDENT)
    {
        printf("Only students can pay their fees.\n");
        return 0;
    }

    /* Find the logged-in student's Student ID */
    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
    {
        printf("Student database not found.\n");
        return 0;
    }

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        if (strcmp(student.userId, loggedInUser->userId) == 0 &&
            student.active == 1)
        {
            strcpy(studentId, student.studentId);
            found = 1;
            break;
        }
    }

    fclose(fp);

    if (!found)
    {
        printf("Active student record not found.\n");
        return 0;
    }

    if (!readString("Enter Fee ID to pay: ", feeId, MAX_ID))
        return 0;

    fp = fopen(FEES_FILE, "r+b");

    if (fp == NULL)
    {
        printf("Fee database not found.\n");
        return 0;
    }

    while (1)
    {
        position = ftell(fp);

        if (fread(&fee, sizeof(FeeRecord), 1, fp) != 1)
            break;

        if (strcmp(fee.feeId, feeId) == 0 &&
            strcmp(fee.studentId, studentId) == 0)
        {
            if (fee.status == FEE_PAID)
            {
                printf("This fee has already been paid.\n");
                fclose(fp);
                return 0;
            }

            time_t now = time(NULL);
            struct tm *date = localtime(&now);

            if (date == NULL)
            {
                printf("Unable to get current date.\n");
                fclose(fp);
                return 0;
            }

            strftime(fee.paymentDate, MAX_DATE,
                     "%Y-%m-%d", date);

            fee.status = FEE_PAID;

            if (fseek(fp, position, SEEK_SET) != 0 ||
                fwrite(&fee, sizeof(FeeRecord), 1, fp) != 1)
            {
                printf("Error updating payment record.\n");
                fclose(fp);
                return 0;
            }

            fclose(fp);

            printf("\nPayment successful!\n");
            printf("Fee ID       : %s\n", fee.feeId);
            printf("Amount       : Rs. %.2f\n", fee.amount);
            printf("Payment Date : %s\n", fee.paymentDate);
            printf("Status       : Paid\n");

            return 1;
        }
    }

    if (ferror(fp))
    {
        printf("Error reading fee database.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("Fee record not found for your account.\n");
    return 0;
}


/* VIEW LOGGED-IN STUDENT'S FEES */
int viewMyFees(const User *loggedInUser)
{
    FILE *fp;
    FILE *studentFp;
    Student student;
    FeeRecord fee;
    char studentId[MAX_ID] = "";
    int found = 0;
    int count = 0;

    if (loggedInUser == NULL ||
        loggedInUser->role != STUDENT)
    {
        printf("Access denied. Student account required.\n");
        return 0;
    }

    studentFp = fopen(STUDENT_FILE, "rb");

    if (studentFp == NULL)
    {
        printf("Student database not found.\n");
        return 0;
    }

    while (fread(&student, sizeof(Student), 1, studentFp) == 1)
    {
        if (strcmp(student.userId, loggedInUser->userId) == 0 &&
            student.active == 1)
        {
            strcpy(studentId, student.studentId);
            found = 1;
            break;
        }
    }

    fclose(studentFp);

    if (!found)
    {
        printf("Active student record not found.\n");
        return 0;
    }

    fp = fopen(FEES_FILE, "rb");

    if (fp == NULL)
    {
        printf("No fee records found.\n");
        return 0;
    }

    printf("\n=============== MY FEE RECORDS ===============\n");

    printf("%-10s %-10s %-15s %-12s %-10s\n",
           "Fee ID", "Semester", "Academic Year",
           "Amount", "Status");

    printf("-------------------------------------------------------------\n");

    while (fread(&fee, sizeof(FeeRecord), 1, fp) == 1)
    {
        if (strcmp(fee.studentId, studentId) == 0)
        {
            printf("%-10s %-10d %-15s Rs.%-9.2f %-10s\n",
                   fee.feeId,
                   fee.semester,
                   fee.academicYear,
                   fee.amount,
                   fee.status == FEE_PAID ? "Paid" : "Pending");

            count++;
        }
    }

    if (ferror(fp))
    {
        printf("Error reading fee records.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    if (count == 0)
        printf("No fee records available for you.\n");
    else
        printf("\nTotal Fee Records: %d\n", count);

    return 1;
}


/* FEES MANAGEMENT MENU */
void feesManagementMenu(const User *loggedInUser)
{
    int choice;

    if (loggedInUser == NULL)
    {
        printf("Invalid user session.\n");
        return;
    }

    if (isAdmin(loggedInUser))
    {
        do
        {
            printf("\n========== FEES MANAGEMENT ==========\n");
            printf("1. Add Transport Fee\n");
            printf("2. View All Fees\n");
            printf("3. Search Fee\n");
            printf("0. Back to Main Menu\n");

            choice = readInteger("Enter your choice: ", 0, 3);

            switch (choice)
            {
                case 1:
                    addFee(loggedInUser);
                    break;

                case 2:
                    viewAllFees(loggedInUser);
                    break;

                case 3:
                    searchFee(loggedInUser);
                    break;

                case 0:
                    printf("Returning to main menu...\n");
                    break;
            }

        } while (choice != 0);
    }
    else if (loggedInUser->role == STUDENT)
    {
        do
        {
            printf("\n========== MY FEES ==========\n");
            printf("1. View My Fees\n");
            printf("2. Pay Fee\n");
            printf("0. Back to Main Menu\n");

            choice = readInteger("Enter your choice: ", 0, 2);

            switch (choice)
            {
                case 1:
                    viewMyFees(loggedInUser);
                    break;

                case 2:
                    payFee(loggedInUser);
                    break;

                case 0:
                    printf("Returning to main menu...\n");
                    break;
            }

        } while (choice != 0);
    }
    else
    {
        printf("Access denied. You cannot access Fees Management.\n");
    }
}

/* SEARCH FEE RECORD */
int searchFee(const User *loggedInUser)
{
    FILE *fp;
    FeeRecord fee;
    char feeId[MAX_ID];

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    if (!readString("\nEnter Fee ID to search: ",
                    feeId, MAX_ID))
        return 0;

    fp = fopen(FEES_FILE, "rb");

    if (fp == NULL)
    {
        printf("Fee database not found.\n");
        return 0;
    }

    while (fread(&fee, sizeof(FeeRecord), 1, fp) == 1)
    {
        if (strcmp(fee.feeId, feeId) == 0)
        {
            printf("\n========== FEE DETAILS ==========\n");
            printf("Fee ID        : %s\n", fee.feeId);
            printf("Student ID    : %s\n", fee.studentId);
            printf("Semester      : %d\n", fee.semester);
            printf("Academic Year : %s\n", fee.academicYear);
            printf("Amount        : Rs. %.2f\n", fee.amount);
            printf("Status        : %s\n",
                   fee.status == FEE_PAID ? "Paid" : "Pending");
            printf("Payment Date  : %s\n",
                   fee.paymentDate[0] != '\0'
                       ? fee.paymentDate : "Not Paid");

            fclose(fp);
            return 1;
        }
    }

    if (ferror(fp))
    {
        printf("Error reading fee database.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("Fee record not found.\n");
    return 0;
}


