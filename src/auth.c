
#include <stdio.h>
#include <string.h>
#include "../include/auth.h"

#define USER_FILE "data/users.dat"

/* Initialize demo user accounts */
void initializeUsers(void)
{
    FILE *fp = fopen(USER_FILE, "rb");

    if (fp != NULL)
    {
        fclose(fp);
        return;
    }

    fp = fopen(USER_FILE, "wb");

    if (fp == NULL)
    {
        printf("Error: Unable to create user data file.\n");
        return;
    }

    User users[] = {
        {"STU001", "Student", "stu123", STUDENT, 1, 0, 0},
        {"DRV001", "Driver", "drv123", DRIVER, 1, 0, 0},
        {"ADM001", "Transport Admin", "adm123", TRANSPORT_ADMIN, 1, 0, 0},
        {"ROOT001", "Super Admin", "root123", SUPER_ADMIN, 1, 0, 0}
    };

    size_t count = sizeof(users) / sizeof(users[0]);

    fwrite(users, sizeof(User), count, fp);

    fclose(fp);

    printf("Demo user accounts initialized.\n");
}

/* Authenticate user using ID and password */
int login(User *loggedInUser)
{
    char userId[MAX_ID];
    char password[MAX_PASSWORD];

    User temp;
    FILE *fp;

    printf("\n========== LOGIN ==========\n");

    printf("Enter User ID: ");
    scanf("%19s", userId);

    printf("Enter Password: ");
    scanf("%29s", password);

    fp = fopen(USER_FILE, "rb");

    if (fp == NULL)
    {
        printf("Error: User database not found.\n");
        return 0;
    }

    while (fread(&temp, sizeof(User), 1, fp) == 1)
    {
        if (strcmp(temp.userId, userId) == 0 &&
            strcmp(temp.password, password) == 0 &&
            temp.active == 1)
        {
            *loggedInUser = temp;
            fclose(fp);

            printf("\nLogin successful! Welcome, %s.\n", temp.name);
            return 1;
        }
    }

    fclose(fp);

    printf("\nInvalid User ID or Password.\n");
    return 0;
}
