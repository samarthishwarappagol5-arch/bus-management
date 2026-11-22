
#include <stdio.h>
#include <string.h>
#include "../include/user_management.h"

#define USER_FILE "data/users.dat"

/* Convert role value into readable text */
const char *getRoleName(UserRole role)
{
    switch (role)
    {
        case STUDENT:
            return "Student";

        case DRIVER:
            return "Driver";

        case TRANSPORT_ADMIN:
            return "Transport Admin";

        case SUPER_ADMIN:
            return "Super Admin";

        default:
            return "Unknown";
    }
}

/* Create a new user account */
int createUser(const User *loggedInUser)
{
    FILE *fp;
    User newUser, temp;
    char confirmPassword[MAX_PASSWORD];
    int roleChoice;

    /* Check authorization */
    if (loggedInUser == NULL ||
        loggedInUser->role != SUPER_ADMIN)
    {
        printf("\nAccess denied! Only Super Admin can create accounts.\n");
        return 0;
    }

    printf("\n========== CREATE USER ==========\n");

    printf("Enter User ID: ");

    if (scanf("%19s", newUser.userId) != 1)
        return 0;

    /* Check duplicate user ID */
    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nError: Cannot open user database.\n");
        return 0;
    }

    while (fread(&temp, sizeof(User), 1, fp) == 1)
    {
        if (strcmp(temp.userId, newUser.userId) == 0)
        {
            printf("\nUser ID already exists!\n");
            fclose(fp);
            return 0;
        }
    }

    if (ferror(fp))
    {
        printf("\nError reading user database.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("Enter Name: ");

    if (scanf(" %49[^\n]", newUser.name) != 1)
        return 0;

    printf("Enter Password: ");

    if (scanf("%29s", newUser.password) != 1)
        return 0;

    printf("Confirm Password: ");

    if (scanf("%29s", confirmPassword) != 1)
        return 0;

    /* Confirm password */
    if (strcmp(newUser.password, confirmPassword) != 0)
    {
        printf("\nPasswords do not match!\n");
        return 0;
    }

    /* Select role */
    printf("\nSelect Role:\n");
    printf("1. Student\n");
    printf("2. Driver\n");
    printf("3. Transport Admin\n");
    printf("4. Super Admin\n");
    printf("Enter role: ");

    if (scanf("%d", &roleChoice) != 1)
    {
        printf("\nInvalid input!\n");
        return 0;
    }

    if (roleChoice < STUDENT || roleChoice > SUPER_ADMIN)
    {
        printf("\nInvalid role!\n");
        return 0;
    }

    newUser.role = (UserRole)roleChoice;

    /* Initialize account status */
    newUser.active = 1;
    newUser.failedAttempts = 0;
    newUser.locked = 0;

    /* Save new account */
    fp = fopen(USER_FILE, "ab");

    if (fp == NULL)
    {
        printf("\nError opening user database!\n");
        return 0;
    }

    if (fwrite(&newUser, sizeof(User), 1, fp) != 1)
    {
        printf("\nError saving user account!\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("\nUser account created successfully!\n");

    return 1;
}

/* View all registered users */
int viewUsers(const User *loggedInUser)
{
    FILE *fp;
    User temp;

    /* Check authorization */
    if (loggedInUser == NULL ||
        loggedInUser->role != SUPER_ADMIN)
    {
        printf("\nAccess denied! Only Super Admin can view users.\n");
        return 0;
    }

    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nError opening user database!\n");
        return 0;
    }

    printf("\n========== REGISTERED USERS ==========\n");

    printf("%-15s %-25s %-20s %-12s\n",
           "USER ID", "NAME", "ROLE", "STATUS");

    printf("--------------------------------------------------------------------------\n");

    while (fread(&temp, sizeof(User), 1, fp) == 1)
    {
        printf("%-15s %-25s %-20s %-12s\n",
               temp.userId,
               temp.name,
               getRoleName(temp.role),
               temp.locked ? "Locked" :
               (temp.active ? "Active" : "Inactive"));
    }

    if (ferror(fp))
    {
        printf("\nError reading user database!\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    return 1;
}

/* Update an existing user account */
int updateUser(const User *loggedInUser)
{
    FILE *fp;
    User users[100];
    int count = 0;
    int found = 0;
    int i;
    int roleChoice;
    char searchId[MAX_ID];
    char confirmPassword[MAX_PASSWORD];
    char choice;

    /* Check authorization */
    if (loggedInUser == NULL ||
        loggedInUser->role != SUPER_ADMIN)
    {
        printf("\nAccess denied! Only Super Admin can update accounts.\n");
        return 0;
    }

    printf("\n========== UPDATE USER ==========\n");
    printf("Enter User ID to update: ");

    if (scanf("%19s", searchId) != 1)
        return 0;

    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nError opening user database!\n");
        return 0;
    }

    /* Read all users */
    while (count < 100 &&
           fread(&users[count], sizeof(User), 1, fp) == 1)
    {
        count++;
    }

    if (ferror(fp))
    {
        printf("\nError reading user database!\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    /* Find the requested user */
    for (i = 0; i < count; i++)
    {
        if (strcmp(users[i].userId, searchId) == 0)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        printf("\nUser not found!\n");
        return 0;
    }

    printf("\nUser found: %s\n", users[i].name);

    /* Update name */
    printf("Do you want to update name? (y/n): ");
    scanf(" %c", &choice);

    if (choice == 'y' || choice == 'Y')
    {
        printf("Enter new name: ");

        if (scanf(" %49[^\n]", users[i].name) != 1)
            return 0;
    }

    /* Update password */
    printf("Do you want to update password? (y/n): ");
    scanf(" %c", &choice);

    if (choice == 'y' || choice == 'Y')
    {
        printf("Enter new password: ");

        if (scanf("%29s", users[i].password) != 1)
            return 0;

        printf("Confirm new password: ");

        if (scanf("%29s", confirmPassword) != 1)
            return 0;

        if (strcmp(users[i].password, confirmPassword) != 0)
        {
            printf("\nPasswords do not match!\n");
            return 0;
        }

        users[i].failedAttempts = 0;
        users[i].locked = 0;
    }

    /* Update role */
    printf("Do you want to update role? (y/n): ");
    scanf(" %c", &choice);

    if (choice == 'y' || choice == 'Y')
    {
        printf("\nSelect new role:\n");
        printf("1. Student\n");
        printf("2. Driver\n");
        printf("3. Transport Admin\n");
        printf("4. Super Admin\n");
        printf("Enter role: ");

        if (scanf("%d", &roleChoice) != 1 ||
            roleChoice < STUDENT ||
            roleChoice > SUPER_ADMIN)
        {
            printf("\nInvalid role!\n");
            return 0;
        }

        users[i].role = (UserRole)roleChoice;
    }

    /* Save updated user records */
    fp = fopen(USER_FILE, "wb");

    if (fp == NULL)
    {
        printf("\nError opening user database!\n");
        return 0;
    }

    if (fwrite(users, sizeof(User), count, fp) != (size_t)count)
    {
        printf("\nError saving updated user records!\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("\nUser account updated successfully!\n");

    return 1;
}

/* Activate or deactivate a user account */
int changeUserStatus(const User *loggedInUser)
{
    FILE *fp;
    User users[100];
    int count = 0;
    int found = 0;
    int i;
    int choice;
    char searchId[MAX_ID];

    /* Check authorization */
    if (loggedInUser == NULL ||
        loggedInUser->role != SUPER_ADMIN)
    {
        printf("\nAccess denied! Only Super Admin can change account status.\n");
        return 0;
    }

    printf("\n========== CHANGE USER STATUS ==========\n");
    printf("Enter User ID: ");

    if (scanf("%19s", searchId) != 1)
        return 0;

    /* Prevent changing own account status */
    if (strcmp(loggedInUser->userId, searchId) == 0)
    {
        printf("\nYou cannot change your own account status!\n");
        return 0;
    }

    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nError opening user database!\n");
        return 0;
    }

    /* Read all user records */
    while (count < 100 &&
           fread(&users[count], sizeof(User), 1, fp) == 1)
    {
        count++;
    }

    if (ferror(fp))
    {
        printf("\nError reading user database!\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    /* Find user */
    for (i = 0; i < count; i++)
    {
        if (strcmp(users[i].userId, searchId) == 0)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        printf("\nUser not found!\n");
        return 0;
    }

    printf("\nUser Name: %s\n", users[i].name);
    printf("Current Status: %s\n",
           users[i].active ? "Active" : "Inactive");

    printf("\nSelect Status:\n");
    printf("1. Activate Account\n");
    printf("2. Deactivate Account\n");
    printf("Enter choice: ");

    if (scanf("%d", &choice) != 1 ||
        (choice != 1 && choice != 2))
    {
        printf("\nInvalid choice!\n");
        return 0;
    }

    users[i].active = (choice == 1) ? 1 : 0;

    /* Save updated records */
    fp = fopen(USER_FILE, "wb");

    if (fp == NULL)
    {
        printf("\nError opening user database!\n");
        return 0;
    }

    if (fwrite(users, sizeof(User), count, fp) != (size_t)count)
    {
        printf("\nError saving user records!\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("\nAccount status changed successfully!\n");

    return 1;
}


/* User and Role Management Menu */
void userManagementMenu(const User *loggedInUser)
{
    int choice;

    if (loggedInUser == NULL ||
        loggedInUser->role != SUPER_ADMIN)
    {
        printf("\nAccess denied! Only Super Admin can access User Management.\n");
        return;
    }

    while (1)
    {
        printf("\n========== USER MANAGEMENT ==========\n");
        printf("1. Create User\n");
        printf("2. View Users\n");
        printf("3. Update User\n");
        printf("4. Change User Status\n");
        printf("0. Back to Main Menu\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("\nInvalid input!\n");
            return;
        }

        switch (choice)
        {
            case 1:
                createUser(loggedInUser);
                break;

            case 2:
                viewUsers(loggedInUser);
                break;

            case 3:
                updateUser(loggedInUser);
                break;

            case 4:
                changeUserStatus(loggedInUser);
                break;

            case 0:
                printf("\nReturning to Main Menu...\n");
                return;

            default:
                printf("\nInvalid choice! Please try again.\n");
        }
    }
}

