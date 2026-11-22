
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/notification.h"

#define NOTIFICATION_FILE "data/notifications.dat"
#define NOTIFICATION_TEMP "data/notifications.tmp"

#define USER_FILE "data/users.dat"

#define STUDENT_FILE "data/students.dat"
#define DRIVER_FILE "data/drivers.dat"
#define BUS_FILE "data/buses.dat"
#define ROUTE_FILE "data/routes.dat"
#define STOP_FILE "data/stops.dat"
#define TRIP_FILE "data/trips.dat"
#define ALLOCATION_FILE "data/allocations.dat"
#define ATTENDANCE_FILE "data/attendance.dat"
#define FEES_FILE "data/fees.dat"
#define COMPLAINT_FILE "data/complaints.dat"
#define MAINTENANCE_FILE "data/maintenance.dat"

/* -------------------------------------------------
   COMMON HELPER FUNCTIONS
------------------------------------------------- */

static void readLine(const char *prompt, char *buffer, size_t size)
{
    int ch;

    printf("%s", prompt);

    if (fgets(buffer, (int)size, stdin) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = '\0';

        if (strchr(buffer, '\0') == buffer + size - 1)
        {
            while ((ch = getchar()) != '\n' && ch != EOF)
            {
            }
        }
    }
    else
    {
        buffer[0] = '\0';
    }
}

static int readChoice(void)
{
    char input[20];
    readLine("Enter choice: ", input, sizeof(input));
    return atoi(input);
}

static int isAdmin(const User *user)
{
    return user != NULL &&
           (user->role == TRANSPORT_ADMIN ||
            user->role == SUPER_ADMIN);
}


static long countRecords(const char *fileName, size_t recordSize)
{
    FILE *fp;
    void *buffer;
    long count = 0;

    fp = fopen(fileName, "rb");

    if (fp == NULL)
    {
        return 0;
    }

    buffer = malloc(recordSize);

    if (buffer == NULL)
    {
        fclose(fp);
        return 0;
    }

    while (fread(buffer, recordSize, 1, fp) == 1)
    {
        count++;
    }

    free(buffer);
    fclose(fp);

    return count;
}


/* -------------------------------------------------
   CHECK WHETHER A USER EXISTS
------------------------------------------------- */

static int userExists(const char *userId)
{
    FILE *fp;
    User user;

    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
    {
        return 0;
    }

    while (fread(&user, sizeof(User), 1, fp) == 1)
    {
        if (strcmp(user.userId, userId) == 0 && user.active)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* -------------------------------------------------
   SEND NOTIFICATION
------------------------------------------------- */

static void sendNotification(void)
{
    FILE *fp;
    Notification notification;
    char recipient[MAX_ID];

    printf("\n========== SEND NOTIFICATION ==========\n");

    readLine("Enter recipient User ID (or ALL): ",
             recipient, sizeof(recipient));

    if (strlen(recipient) == 0)
    {
        printf("Recipient ID cannot be empty.\n");
        return;
    }

    if (strcmp(recipient, "ALL") != 0 &&
        !userExists(recipient))
    {
        printf("User not found or inactive.\n");
        return;
    }

    memset(&notification, 0, sizeof(Notification));

    snprintf(notification.notificationId,
             sizeof(notification.notificationId),
             "N%ld", (long)time(NULL));

    strcpy(notification.recipientUserId, recipient);

    readLine("Enter notification message: ",
             notification.message,
             sizeof(notification.message));

    if (strlen(notification.message) == 0)
    {
        printf("Message cannot be empty.\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *timeInfo = localtime(&now);

    if (timeInfo != NULL)
    {
        strftime(notification.createdAt,
                 sizeof(notification.createdAt),
                 "%Y-%m-%d %H:%M",
                 timeInfo);
    }

    notification.isRead = 0;

    fp = fopen(NOTIFICATION_FILE, "ab");

    if (fp == NULL)
    {
        printf("Unable to open notification file.\n");
        return;
    }

    if (fwrite(&notification, sizeof(Notification), 1, fp) == 1)
    {
        printf("Notification sent successfully.\n");
    }
    else
    {
        printf("Failed to save notification.\n");
    }

    fclose(fp);
}

/* -------------------------------------------------
   VIEW NOTIFICATIONS
------------------------------------------------- */

static void viewNotifications(const User *loggedInUser)
{
    FILE *fp;
    Notification notification;
    int found = 0;

    fp = fopen(NOTIFICATION_FILE, "rb");

    printf("\n========== NOTIFICATIONS ==========\n");

    if (fp == NULL)
    {
        printf("No notifications available.\n");
        return;
    }

    while (fread(&notification, sizeof(Notification), 1, fp) == 1)
    {
        int visible = isAdmin(loggedInUser) ||
                      strcmp(notification.recipientUserId,
                             loggedInUser->userId) == 0 ||
                      strcmp(notification.recipientUserId, "ALL") == 0;

        if (!visible)
        {
            continue;
        }

        found = 1;

        printf("\nNotification ID : %s\n",
               notification.notificationId);

        printf("Recipient       : %s\n",
               notification.recipientUserId);

        printf("Message         : %s\n",
               notification.message);

        printf("Created At      : %s\n",
               notification.createdAt);

        printf("Status          : %s\n",
               notification.isRead ? "Read" : "Unread");

        printf("-----------------------------------\n");
    }

    if (!found)
    {
        printf("No notifications found.\n");
    }

    fclose(fp);
}

/* -------------------------------------------------
   MARK NOTIFICATION AS READ
------------------------------------------------- */

static void markNotificationRead(const User *loggedInUser)
{
    FILE *fp;
    FILE *temp;
    Notification notification;
    char notificationId[MAX_ID];
    int found = 0;

    readLine("Enter Notification ID: ",
             notificationId, sizeof(notificationId));

    fp = fopen(NOTIFICATION_FILE, "rb");

    if (fp == NULL)
    {
        printf("No notifications available.\n");
        return;
    }

    temp = fopen(NOTIFICATION_TEMP, "wb");

    if (temp == NULL)
    {
        fclose(fp);
        printf("Unable to create temporary file.\n");
        return;
    }

    while (fread(&notification, sizeof(Notification), 1, fp) == 1)
    {
        if (strcmp(notification.notificationId, notificationId) == 0 &&
            (isAdmin(loggedInUser) ||
             strcmp(notification.recipientUserId,
                    loggedInUser->userId) == 0 ||
             strcmp(notification.recipientUserId, "ALL") == 0))
        {
            notification.isRead = 1;
            found = 1;
        }

        fwrite(&notification, sizeof(Notification), 1, temp);
    }

    fclose(fp);
    fclose(temp);

    remove(NOTIFICATION_FILE);
    rename(NOTIFICATION_TEMP, NOTIFICATION_FILE);

    if (found)
    {
        printf("Notification marked as read.\n");
    }
    else
    {
        printf("Notification not found or access denied.\n");
    }
}

/* -------------------------------------------------
   DELETE NOTIFICATION
------------------------------------------------- */

static void deleteNotification(const User *loggedInUser)
{
    FILE *fp;
    FILE *temp;
    Notification notification;
    char notificationId[MAX_ID];
    int found = 0;

    readLine("Enter Notification ID to delete: ",
             notificationId, sizeof(notificationId));

    fp = fopen(NOTIFICATION_FILE, "rb");

    if (fp == NULL)
    {
        printf("No notifications available.\n");
        return;
    }

    temp = fopen(NOTIFICATION_TEMP, "wb");

    if (temp == NULL)
    {
        fclose(fp);
        printf("Unable to create temporary file.\n");
        return;
    }

    while (fread(&notification, sizeof(Notification), 1, fp) == 1)
    {
        int canDelete = isAdmin(loggedInUser) ||
                        strcmp(notification.recipientUserId,
                               loggedInUser->userId) == 0;

        if (strcmp(notification.notificationId, notificationId) == 0 &&
            canDelete)
        {
            found = 1;
            continue;
        }

        fwrite(&notification, sizeof(Notification), 1, temp);
    }

    fclose(fp);
    fclose(temp);

    remove(NOTIFICATION_FILE);
    rename(NOTIFICATION_TEMP, NOTIFICATION_FILE);

    if (found)
    {
        printf("Notification deleted successfully.\n");
    }
    else
    {
        printf("Notification not found or access denied.\n");
    }
}

/* -------------------------------------------------
   NOTIFICATION MANAGEMENT MENU
------------------------------------------------- */

void notificationManagementMenu(const User *loggedInUser)
{
    int choice;

    if (loggedInUser == NULL)
    {
        printf("Invalid user.\n");
        return;
    }

    do
    {
        printf("\n========== NOTIFICATION MANAGEMENT ==========\n");
        printf("1. View Notifications\n");
        printf("2. Mark Notification as Read\n");
        printf("3. Delete Notification\n");

        if (isAdmin(loggedInUser))
        {
            printf("4. Send Notification\n");
        }

        printf("0. Back\n");

        choice = readChoice();

        switch (choice)
        {
            case 1:
                viewNotifications(loggedInUser);
                break;

            case 2:
                markNotificationRead(loggedInUser);
                break;

            case 3:
                deleteNotification(loggedInUser);
                break;

            case 4:
                if (isAdmin(loggedInUser))
                {
                    sendNotification();
                }
                else
                {
                    printf("Invalid choice.\n");
                }
                break;

            case 0:
                printf("Returning to previous menu.\n");
                break;

            default:
                printf("Invalid choice.\n");
        }

    } while (choice != 0);
}

/* -------------------------------------------------
   REPORT: FEE SUMMARY
------------------------------------------------- */

static void generateFeeReport(void)
{
    FILE *fp;
    FeeRecord fee;

    int paid = 0;
    int pending = 0;
    float totalAmount = 0.0f;
    float paidAmount = 0.0f;
    float pendingAmount = 0.0f;

    fp = fopen(FEES_FILE, "rb");

    printf("\n========== FEE REPORT ==========\n");

    if (fp == NULL)
    {
        printf("No fee records available.\n");
        return;
    }

    while (fread(&fee, sizeof(FeeRecord), 1, fp) == 1)
    {
        totalAmount += fee.amount;

        if (fee.status == FEE_PAID)
        {
            paid++;
            paidAmount += fee.amount;
        }
        else
        {
            pending++;
            pendingAmount += fee.amount;
        }
    }

    fclose(fp);

    printf("Total Fee Records : %d\n", paid + pending);
    printf("Paid Records      : %d\n", paid);
    printf("Pending Records   : %d\n", pending);
    printf("Total Amount      : %.2f\n", totalAmount);
    printf("Collected Amount  : %.2f\n", paidAmount);
    printf("Pending Amount    : %.2f\n", pendingAmount);
}

/* -------------------------------------------------
   REPORT: COMPLAINT SUMMARY
------------------------------------------------- */

static void generateComplaintReport(void)
{
    FILE *fp;
    Complaint complaint;

    int total = 0;
    int open = 0;
    int resolved = 0;

    fp = fopen(COMPLAINT_FILE, "rb");

    printf("\n========== COMPLAINT REPORT ==========\n");

    if (fp == NULL)
    {
        printf("No complaint records available.\n");
        return;
    }

    while (fread(&complaint, sizeof(Complaint), 1, fp) == 1)
    {
        total++;

        if (complaint.status == COMPLAINT_OPEN)
        {
            open++;
        }
        else if (complaint.status == COMPLAINT_RESOLVED)
        {
            resolved++;
        }
    }

    fclose(fp);

    printf("Total Complaints    : %d\n", total);
    printf("Open Complaints     : %d\n", open);
    printf("Resolved Complaints : %d\n", resolved);
}

/* -------------------------------------------------
   REPORT: ATTENDANCE SUMMARY
------------------------------------------------- */

static void generateAttendanceReport(void)
{
    FILE *fp;
    Attendance attendance;

    int total = 0;
    int present = 0;
    int absent = 0;

    fp = fopen(ATTENDANCE_FILE, "rb");

    printf("\n========== ATTENDANCE REPORT ==========\n");

    if (fp == NULL)
    {
        printf("No attendance records available.\n");
        return;
    }

    while (fread(&attendance, sizeof(Attendance), 1, fp) == 1)
    {
        total++;

        if (attendance.status == PRESENT)
        {
            present++;
        }
        else if (attendance.status == ABSENT)
        {
            absent++;
        }
    }

    fclose(fp);

    printf("Total Records : %d\n", total);
    printf("Present       : %d\n", present);
    printf("Absent        : %d\n", absent);

    if (total > 0)
    {
        printf("Attendance Percentage: %.2f%%\n",
               (float)present * 100.0f / total);
    }
}

/* -------------------------------------------------
   OVERALL SYSTEM REPORT
------------------------------------------------- */

static void generateOverallReport(void)
{
    printf("\n========== OVERALL SYSTEM REPORT ==========\n");

    printf("Users               : %ld\n",
           countRecords(USER_FILE, sizeof(User)));

    printf("Students            : %ld\n",
           countRecords(STUDENT_FILE, sizeof(Student)));

    printf("Drivers             : %ld\n",
           countRecords(DRIVER_FILE, sizeof(Driver)));

    printf("Buses               : %ld\n",
           countRecords(BUS_FILE, sizeof(Bus)));

    printf("Routes              : %ld\n",
           countRecords(ROUTE_FILE, sizeof(Route)));

    printf("Stops               : %ld\n",
           countRecords(STOP_FILE, sizeof(Stop)));

    printf("Trips               : %ld\n",
           countRecords(TRIP_FILE, sizeof(Trip)));

    printf("Student Allocations : %ld\n",
           countRecords(ALLOCATION_FILE, sizeof(StudentAllocation)));

    printf("Attendance Records  : %ld\n",
           countRecords(ATTENDANCE_FILE, sizeof(Attendance)));

    printf("Fee Records         : %ld\n",
           countRecords(FEES_FILE, sizeof(FeeRecord)));

    printf("Complaints          : %ld\n",
           countRecords(COMPLAINT_FILE, sizeof(Complaint)));

    printf("Maintenance Records : %ld\n",
           countRecords(MAINTENANCE_FILE, sizeof(MaintenanceReport)));

    printf("Notifications       : %ld\n",
           countRecords(NOTIFICATION_FILE, sizeof(Notification)));
}

/* -------------------------------------------------
   REPORT MANAGEMENT MENU
------------------------------------------------- */

void reportManagementMenu(const User *loggedInUser)
{
    int choice;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin privileges required.\n");
        return;
    }

    do
    {
        printf("\n========== REPORT MANAGEMENT ==========\n");
        printf("1. Overall System Report\n");
        printf("2. Fee Report\n");
        printf("3. Complaint Report\n");
        printf("4. Attendance Report\n");
        printf("0. Back\n");

        choice = readChoice();

        switch (choice)
        {
            case 1:
                generateOverallReport();
                break;

            case 2:
                generateFeeReport();
                break;

            case 3:
                generateComplaintReport();
                break;

            case 4:
                generateAttendanceReport();
                break;

            case 0:
                printf("Returning to previous menu.\n");
                break;

            default:
                printf("Invalid choice.\n");
        }

    } while (choice != 0);
}
