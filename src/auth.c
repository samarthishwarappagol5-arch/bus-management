
#include <stdio.h>
#include <string.h>
#include "../include/auth.h"

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#define USER_FILE "data/users.dat"

static int readLine(const char *prompt, char *buffer, size_t size)
{
    size_t n;
    int ch;
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) return 0;
    n = strcspn(buffer, "\r\n");
    if (buffer[n] == '\0' && n == size - 1)
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    buffer[n] = '\0';
    return 1;
}

static int readHiddenPassword(const char *prompt, char *buffer, size_t size)
{
    size_t n = 0;
    int ch;
    printf("%s", prompt);
    fflush(stdout);
#ifdef _WIN32
    while ((ch = _getch()) != '\r' && ch != '\n')
    {
        if (ch == 3) return 0;
        if (ch == '\b') { if (n > 0) --n; continue; }
        if (ch >= 32 && ch <= 126 && n + 1 < size) buffer[n++] = (char)ch;
    }
    putchar('\n');
#else
    {
        struct termios oldSettings, hiddenSettings;
        int terminal = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldSettings) == 0;
        if (terminal)
        {
            hiddenSettings = oldSettings;
            hiddenSettings.c_lflag &= (tcflag_t)~ECHO;
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &hiddenSettings);
        }
        while ((ch = getchar()) != EOF && ch != '\n')
        {
            if (ch == 127 || ch == '\b') { if (n > 0) --n; }
            else if (ch >= 32 && ch <= 126 && n + 1 < size) buffer[n++] = (char)ch;
        }
        if (terminal) { tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldSettings); putchar('\n'); }
        if (ch == EOF) return 0;
    }
#endif
    buffer[n] = '\0';
    return 1;
}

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
    char confirmation[MAX_PASSWORD];

    User temp;
    FILE *fp;

    printf("\n========== LOGIN ==========\n");

    if (!readLine("Enter User ID: ", userId, sizeof(userId)) ||
        !readHiddenPassword("Enter Password: ", password, sizeof(password)) ||
        !readHiddenPassword("Confirm Password: ", confirmation, sizeof(confirmation)))
        return 0;

    if (strcmp(password, confirmation) != 0)
    {
        memset(password, 0, sizeof(password));
        memset(confirmation, 0, sizeof(confirmation));
        puts("Passwords do not match. Login cancelled.");
        return 0;
    }
    memset(confirmation, 0, sizeof(confirmation));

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
            memset(password, 0, sizeof(password));
            return 1;
        }
    }

    fclose(fp);

    memset(password, 0, sizeof(password));
    printf("\nInvalid User ID or Password.\n");
    return 0;
}
