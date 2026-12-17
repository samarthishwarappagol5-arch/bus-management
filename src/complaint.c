
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/complaint.h"

#define COMPLAINT_FILE "data/complaints.dat"
#define STUDENT_FILE "data/students.dat"
#define TEMP_FILE "data/complaints.tmp"

/* Check whether user is an administrator */
static int isAdmin(const User *user)
{
    return user != NULL &&
           (user->role == TRANSPORT_ADMIN ||
            user->role == SUPER_ADMIN);
}

/* Remove newline from input */
static void removeNewline(char *str)
{
    str[strcspn(str, "\n")] = '\0';
}

/* Read a non-empty string safely */
static int readInput(const char *prompt, char *buffer, int size)
{
    int ch;

    printf("%s", prompt);

    if (fgets(buffer, size, stdin) == NULL)
        return 0;

    if (strchr(buffer, '\n') == NULL)
    {
        while ((ch = getchar()) != '\n' && ch != EOF);
        printf("Input too long.\n");
        return 0;
    }

    removeNewline(buffer);

    if (strlen(buffer) == 0)
    {
        printf("Input cannot be empty.\n");
        return 0;
    }

    return 1;
}

/* Generate current timestamp */
static void getCurrentTimestamp(char *timestamp)
{
    time_t now;
    struct tm *timeInfo;

    now = time(NULL);
    timeInfo = localtime(&now);

    if (timeInfo != NULL)
        strftime(timestamp, MAX_TIMESTAMP, "%Y-%m-%d %H:%M:%S",
                 timeInfo);
    else
        timestamp[0] = '\0';
}

/* Find student ID using logged-in user's ID */
static int getStudentId(const char *userId, char *studentId)
{
    FILE *fp;
    Student student;

    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
        return 0;

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        if (strcmp(student.userId, userId) == 0 &&
            student.active == 1)
        {
            strcpy(studentId, student.studentId);
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Generate unique complaint ID */
static void generateComplaintId(char *complaintId)
{
    FILE *fp;
    Complaint complaint;
    unsigned int maxId = 0;
    unsigned int currentId;

    fp = fopen(COMPLAINT_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&complaint, sizeof(Complaint), 1, fp) == 1)
        {
            if (sscanf(complaint.complaintId,
                       "CMP%u", &currentId) == 1)
            {
                if (currentId > maxId)
                    maxId = currentId;
            }
        }

        fclose(fp);
    }

    snprintf(complaintId, MAX_ID, "CMP%03u", maxId + 1);
}

/* Submit a new complaint */
int submitComplaint(const User *loggedInUser)
{
    FILE *fp;
    Complaint complaint;

    if (loggedInUser == NULL ||
        loggedInUser->role != STUDENT)
    {
        printf("Access denied. Only students can submit complaints.\n");
        return 0;
    }

    memset(&complaint, 0, sizeof(Complaint));

    if (!getStudentId(loggedInUser->userId,
                      complaint.studentId))
    {
        printf("Student record not found or inactive.\n");
        return 0;
    }

    generateComplaintId(complaint.complaintId);

    if (!readInput("Enter complaint description: ",
                   complaint.complaintText,
                   MAX_COMPLAINT_TEXT))
        return 0;

    strcpy(complaint.responseText, "");
    complaint.respondedAt[0] = '\0';

    getCurrentTimestamp(complaint.createdAt);

    complaint.status = COMPLAINT_OPEN;

    fp = fopen(COMPLAINT_FILE, "ab");

    if (fp == NULL)
    {
        printf("Unable to open complaint file.\n");
        return 0;
    }

    if (fwrite(&complaint, sizeof(Complaint), 1, fp) != 1)
    {
        printf("Failed to save complaint.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("\nComplaint submitted successfully!\n");
    printf("Complaint ID: %s\n", complaint.complaintId);

    return 1;
}

/* View all complaints - Admin only */
void viewAllComplaints(const User *loggedInUser)
{
    FILE *fp;
    Complaint complaint;
    int found = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return;
    }

    fp = fopen(COMPLAINT_FILE, "rb");

    if (fp == NULL)
    {
        printf("No complaints available.\n");
        return;
    }

    printf("\n========== ALL COMPLAINTS ==========\n");

    while (fread(&complaint, sizeof(Complaint), 1, fp) == 1)
    {
        found = 1;

        printf("\nComplaint ID : %s\n", complaint.complaintId);
        printf("Student ID   : %s\n", complaint.studentId);
        printf("Description  : %s\n", complaint.complaintText);
        printf("Created At   : %s\n", complaint.createdAt);
        printf("Response     : %s\n",
               strlen(complaint.responseText) ?
               complaint.responseText : "No response yet");

        printf("Responded At : %s\n",
               strlen(complaint.respondedAt) ?
               complaint.respondedAt : "Not responded");

        printf("Status       : %s\n",
               complaint.status == COMPLAINT_RESOLVED ?
               "Resolved" : "Open");

        printf("------------------------------------\n");
    }

    if (!found)
        printf("No complaints found.\n");

    fclose(fp);
}

/* View complaints submitted by logged-in student */
void viewMyComplaints(const User *loggedInUser)
{
    FILE *fp;
    Complaint complaint;
    char studentId[MAX_ID];
    int found = 0;

    if (loggedInUser == NULL ||
        loggedInUser->role != STUDENT)
    {
        printf("Access denied. Student permission required.\n");
        return;
    }

    if (!getStudentId(loggedInUser->userId, studentId))
    {
        printf("Student record not found.\n");
        return;
    }

    fp = fopen(COMPLAINT_FILE, "rb");

    if (fp == NULL)
    {
        printf("No complaints available.\n");
        return;
    }

    printf("\n========== MY COMPLAINTS ==========\n");

    while (fread(&complaint, sizeof(Complaint), 1, fp) == 1)
    {
        if (strcmp(complaint.studentId, studentId) == 0)
        {
            found = 1;

            printf("\nComplaint ID : %s\n", complaint.complaintId);
            printf("Description  : %s\n", complaint.complaintText);
            printf("Created At   : %s\n", complaint.createdAt);

            printf("Response     : %s\n",
                   strlen(complaint.responseText) ?
                   complaint.responseText : "No response yet");

            printf("Status       : %s\n",
                   complaint.status == COMPLAINT_RESOLVED ?
                   "Resolved" : "Open");

            printf("------------------------------------\n");
        }
    }

    if (!found)
        printf("You have not submitted any complaints.\n");

    fclose(fp);
}

/* Update complaint response and status - Admin only */
int updateComplaintStatus(const User *loggedInUser)
{
    FILE *fp;
    Complaint complaint;
    char complaintId[MAX_ID];
    char response[MAX_RESPONSE_TEXT];
    int found = 0;
    int status;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    if (!readInput("Enter complaint ID: ",
                   complaintId, MAX_ID))
        return 0;

    fp = fopen(COMPLAINT_FILE, "r+b");

    if (fp == NULL)
    {
        printf("Unable to open complaint file.\n");
        return 0;
    }

    while (fread(&complaint, sizeof(Complaint), 1, fp) == 1)
    {
        if (strcmp(complaint.complaintId, complaintId) == 0)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        printf("Complaint not found.\n");
        fclose(fp);
        return 0;
    }

    if (!readInput("Enter admin response: ",
                   response, MAX_RESPONSE_TEXT))
    {
        fclose(fp);
        return 0;
    }

    printf("\n1. Keep Open\n");
    printf("2. Mark Resolved\n");
    printf("Enter status: ");

    if (scanf("%d", &status) != 1 ||
        (status != 1 && status != 2))
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
        printf("Invalid status.\n");
        fclose(fp);
        return 0;
    }

    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }

    strcpy(complaint.responseText, response);

    complaint.status = (status == 2) ?
                       COMPLAINT_RESOLVED : COMPLAINT_OPEN;

    getCurrentTimestamp(complaint.respondedAt);

    if (fseek(fp, -(long)sizeof(Complaint), SEEK_CUR) != 0 ||
        fwrite(&complaint, sizeof(Complaint), 1, fp) != 1)
    {
        printf("Failed to update complaint.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("Complaint updated successfully.\n");
    return 1;
}

/* Delete complaint - Admin only */
int deleteComplaint(const User *loggedInUser)
{
    FILE *fp;
    FILE *temp;
    Complaint complaint;
    char complaintId[MAX_ID];
    int found = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    if (!readInput("Enter complaint ID to delete: ",
                   complaintId, MAX_ID))
        return 0;

    fp = fopen(COMPLAINT_FILE, "rb");

    if (fp == NULL)
    {
        printf("No complaints available.\n");
        return 0;
    }

    temp = fopen(TEMP_FILE, "wb");

    if (temp == NULL)
    {
        printf("Unable to create temporary file.\n");
        fclose(fp);
        return 0;
    }

    while (fread(&complaint, sizeof(Complaint), 1, fp) == 1)
    {
        if (strcmp(complaint.complaintId, complaintId) == 0)
        {
            found = 1;
            continue;
        }

        if (fwrite(&complaint, sizeof(Complaint), 1, temp) != 1)
        {
            printf("Failed to write temporary file.\n");
            fclose(fp);
            fclose(temp);
            remove(TEMP_FILE);
            return 0;
        }
    }

    fclose(fp);

    if (fclose(temp) != 0)
    {
        printf("Failed to close temporary file.\n");
        remove(TEMP_FILE);
        return 0;
    }

    if (!found)
    {
        printf("Complaint not found.\n");
        remove(TEMP_FILE);
        return 0;
    }

    if (remove(COMPLAINT_FILE) != 0)
    {
        printf("Unable to replace complaint file.\n");
        remove(TEMP_FILE);
        return 0;
    }

    if (rename(TEMP_FILE, COMPLAINT_FILE) != 0)
    {
        printf("Unable to finalize complaint deletion.\n");
        return 0;
    }

    printf("Complaint deleted successfully.\n");
    return 1;
}
