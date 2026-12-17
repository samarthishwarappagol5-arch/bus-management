#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <direct.h>
#define change_directory _chdir
#else
#include <unistd.h>
#define change_directory chdir
#endif
#include "../include/auth.h"
#include "../include/module2.h"
#include "../include/module3.h"
#include "../include/module4.h"
#include "../include/module5.h"
#include "../include/module6.h"
#include "../include/studem.h"
#include "../include/fees.h"
#include "../include/notification.h"
#include "../include/complaint.h"
#include "../include/report.h"

static int readChoice(const char *prompt)
{
    char input[32];
    char *end;
    long value;
    printf("%s", prompt);
    if (fgets(input, sizeof input, stdin) == NULL) return -1;
    value = strtol(input, &end, 10);
    if (end == input) return -1;
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') ++end;
    return *end == '\0' ? (int)value : -1;
}

static void complaintMenu(const User *user)
{
    int admin = user->role == TRANSPORT_ADMIN || user->role == SUPER_ADMIN;
    int choice;
    for (;;)
    {
        puts("\n========== COMPLAINT MANAGEMENT ==========");
        if (admin) puts("1. View all complaints\n2. Update complaint status\n3. Delete complaint\n0. Back");
        else puts("1. Submit complaint\n2. View my complaints\n0. Back");
        choice = readChoice("Choose: ");
        if (choice == 0) return;
        if (admin)
        {
            if (choice == 1) viewAllComplaints(user);
            else if (choice == 2) updateComplaintStatus(user);
            else if (choice == 3) deleteComplaint(user);
            else puts("Invalid choice.");
        }
        else
        {
            if (choice == 1) submitComplaint(user);
            else if (choice == 2) viewMyComplaints(user);
            else puts("Invalid choice.");
        }
    }
}

static void userMenu(const User *user)
{
    int choice;
    int admin = user->role == TRANSPORT_ADMIN || user->role == SUPER_ADMIN;
    int root = user->role == SUPER_ADMIN;
    for (;;)
    {
        puts("\n========== SYSTEM MENU ==========");
        if (root)
            puts("1. Module 2 - User and Role Management\n2. Module 3 - Driver and Bus Management\n3. Module 4 - Route and Stop Management\n4. Module 5 - Trip and Bus Allocation\n5. Module 6 - Driver Attendance\n6. Student Management\n7. Fees Management\n8. Reports\n9. Notification Management\n10. Complaint Management\n0. Back to main menu");
        else if (admin)
            puts("1. Module 3 - Driver and Bus Management\n2. Module 4 - Route and Stop Management\n3. Module 5 - Trip and Bus Allocation\n4. Module 6 - Driver Attendance\n5. Student Management\n6. Fees Management\n7. Reports\n8. Notification Management\n9. Complaint Management\n0. Back to main menu");
        else if (user->role == STUDENT)
            puts("1. Student Operations\n0. Back to main menu");
        else
            puts("1. Notification Management\n2. Complaint Management\n0. Back to main menu");

        choice = readChoice("Choose: ");
        if (choice == 0) return;
        if (root)
        {
            switch (choice) {
                case 1: module2Menu(user->role); break;
                case 2: module3Menu(user->role); break;
                case 3: module4Menu(user->role); break;
                case 4: module5Menu(user->role); break;
                case 5: module6Menu(user->role); break;
                case 6: studentManagementMenu(user); break;
                case 7: feesManagementMenu(user); break;
                case 8: reportManagementMenu(user); break;
                case 9: notificationManagementMenu(user); break;
                case 10: complaintMenu(user); break;
                default: puts("Invalid choice.");
            }
        }
        else if (admin)
        {
            switch (choice) {
                case 1: module3Menu(user->role); break;
                case 2: module4Menu(user->role); break;
                case 3: module5Menu(user->role); break;
                case 4: module6Menu(user->role); break;
                case 5: studentManagementMenu(user); break;
                case 6: feesManagementMenu(user); break;
                case 7: reportManagementMenu(user); break;
                case 8: notificationManagementMenu(user); break;
                case 9: complaintMenu(user); break;
                default: puts("Invalid choice.");
            }
        }
        else if (user->role == STUDENT)
        {
            switch (choice) {
                case 1: studentManagementMenu(user); break;
                default: puts("Invalid choice.");
            }
        }
        else
        {
            switch (choice) {
                case 1: notificationManagementMenu(user); break;
                case 2: complaintMenu(user); break;
                default: puts("Invalid choice.");
            }
        }
    }
}

int main(void)
{
    User loggedInUser;
    int choice;
    FILE *localUsers = fopen("data/users.dat", "rb");
    if (localUsers != NULL)
    {
        int localHasData;
        fseek(localUsers, 0, SEEK_END);
        localHasData = ftell(localUsers) > 0;
        fclose(localUsers);
        if (!localHasData)
        {
            FILE *parentUsers = fopen("../data/users.dat", "rb");
            if (parentUsers != NULL)
            {
                int parentHasData;
                fseek(parentUsers, 0, SEEK_END);
                parentHasData = ftell(parentUsers) > 0;
                fclose(parentUsers);
                if (parentHasData)
                    change_directory("..");
            }
        }
    }
    initializeUsers();
    for (;;)
    {
        puts("\n====================================\n SMART COLLEGE BUS MANAGEMENT\n====================================\n1. Login\n0. Exit");
        choice = readChoice("Enter your choice: ");
        if (choice == 0) { puts("Thank you for using the system!"); break; }
        if (choice == 1)
        {
            if (login(&loggedInUser))
            {
                printf("Logged in as: %s\n", loggedInUser.name);
                userMenu(&loggedInUser);
            }
        }
        else puts("Invalid choice.");
    }
    return 0;
}
