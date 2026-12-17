
















#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/maintaince.h"

#define MAINTENANCE_FILE "data/maintenance.dat"
#define BUS_FILE "data/buses.dat"
#define TEMP_FILE "data/maintenance.tmp"

/* Check administrator permissions */
static int isAdmin(const User *loggedInUser)
{
    return loggedInUser != NULL &&
           (loggedInUser->role == TRANSPORT_ADMIN ||
            loggedInUser->role == SUPER_ADMIN);
}

/* Remove newline character */
static void removeNewline(char *str)
{
    str[strcspn(str, "\n")] = '\0';
}

/* Read non-empty input safely */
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

/* Check whether bus exists and is active */
static int isValidBus(const char *busId)
{
    FILE *fp;
    Bus bus;

    fp = fopen(BUS_FILE, "rb");

    if (fp == NULL)
        return 0;

    while (fread(&bus, sizeof(Bus), 1, fp) == 1)
    {
        if (strcmp(bus.busId, busId) == 0 &&
            bus.active == 1)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Generate unique maintenance ID */
static void generateMaintenanceId(char *maintenanceId)
{
    FILE *fp;
    MaintenanceReport report;

    unsigned int maxId = 0;
    unsigned int currentId;

    fp = fopen(MAINTENANCE_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&report, sizeof(MaintenanceReport), 1, fp) == 1)
        {
            if (sscanf(report.maintenanceId,
                       "MNT%u", &currentId) == 1)
            {
                if (currentId > maxId)
                    maxId = currentId;
            }
        }

        fclose(fp);
    }

    snprintf(maintenanceId, MAX_ID, "MNT%03u", maxId + 1);
}

/* Add a new maintenance record */
int addMaintenance(const User *loggedInUser)
{
    FILE *fp;
    MaintenanceReport report;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    memset(&report, 0, sizeof(MaintenanceReport));

    if (!readInput("Enter Bus ID: ",
                   report.busId, MAX_ID))
        return 0;

    if (!isValidBus(report.busId))
    {
        printf("Invalid or inactive Bus ID.\n");
        return 0;
    }

    if (!readInput("Enter maintenance description: ",
                   report.description, MAX_DESCRIPTION))
        return 0;

    if (!readInput("Enter maintenance date (YYYY-MM-DD): ",
                   report.date, MAX_DATE))
        return 0;

    generateMaintenanceId(report.maintenanceId);

    fp = fopen(MAINTENANCE_FILE, "ab");

    if (fp == NULL)
    {
        printf("Unable to open maintenance file.\n");
        return 0;
    }

    if (fwrite(&report, sizeof(MaintenanceReport), 1, fp) != 1)
    {
        printf("Failed to save maintenance record.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("\nMaintenance record added successfully!\n");
    printf("Maintenance ID: %s\n", report.maintenanceId);

    return 1;
}

/* View all maintenance records */
void viewAllMaintenance(const User *loggedInUser)
{
    FILE *fp;
    MaintenanceReport report;
    int found = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return;
    }

    fp = fopen(MAINTENANCE_FILE, "rb");

    if (fp == NULL)
    {
        printf("No maintenance records available.\n");
        return;
    }

    printf("\n========== MAINTENANCE RECORDS ==========\n");

    while (fread(&report, sizeof(MaintenanceReport), 1, fp) == 1)
    {
        found = 1;

        printf("\nMaintenance ID : %s\n", report.maintenanceId);
        printf("Bus ID         : %s\n", report.busId);
        printf("Description    : %s\n", report.description);
        printf("Date           : %s\n", report.date);

        printf("-----------------------------------------\n");
    }

    if (!found)
        printf("No maintenance records found.\n");

    fclose(fp);
}

/* Search maintenance records using Bus ID */
void searchMaintenanceByBus(const User *loggedInUser)
{
    FILE *fp;
    MaintenanceReport report;
    char busId[MAX_ID];
    int found = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return;
    }

    if (!readInput("Enter Bus ID to search: ",
                   busId, MAX_ID))
        return;

    fp = fopen(MAINTENANCE_FILE, "rb");

    if (fp == NULL)
    {
        printf("No maintenance records available.\n");
        return;
    }

    printf("\n========== BUS MAINTENANCE HISTORY ==========\n");

    while (fread(&report, sizeof(MaintenanceReport), 1, fp) == 1)
    {
        if (strcmp(report.busId, busId) == 0)
        {
            found = 1;

            printf("\nMaintenance ID : %s\n", report.maintenanceId);
            printf("Bus ID         : %s\n", report.busId);
            printf("Description    : %s\n", report.description);
            printf("Date           : %s\n", report.date);

            printf("---------------------------------------------\n");
        }
    }

    if (!found)
        printf("No maintenance history found for Bus ID: %s\n", busId);

    fclose(fp);
}

/* Update an existing maintenance record */
int updateMaintenance(const User *loggedInUser)
{
    FILE *fp;
    MaintenanceReport report;
    char maintenanceId[MAX_ID];
    char description[MAX_DESCRIPTION];
    char date[MAX_DATE];
    int found = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    if (!readInput("Enter Maintenance ID to update: ",
                   maintenanceId, MAX_ID))
        return 0;

    fp = fopen(MAINTENANCE_FILE, "r+b");

    if (fp == NULL)
    {
        printf("No maintenance records available.\n");
        return 0;
    }

    while (fread(&report, sizeof(MaintenanceReport), 1, fp) == 1)
    {
        if (strcmp(report.maintenanceId, maintenanceId) == 0)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        printf("Maintenance record not found.\n");
        fclose(fp);
        return 0;
    }

    printf("\nCurrent Description: %s\n", report.description);
    printf("Current Date: %s\n", report.date);

    if (!readInput("Enter new description: ",
                   description, MAX_DESCRIPTION))
    {
        fclose(fp);
        return 0;
    }

    if (!readInput("Enter new date (YYYY-MM-DD): ",
                   date, MAX_DATE))
    {
        fclose(fp);
        return 0;
    }

    strcpy(report.description, description);
    strcpy(report.date, date);

    if (fseek(fp, -(long)sizeof(MaintenanceReport), SEEK_CUR) != 0 ||
        fwrite(&report, sizeof(MaintenanceReport), 1, fp) != 1)
    {
        printf("Failed to update maintenance record.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("Maintenance record updated successfully.\n");

    return 1;
}

/* Delete a maintenance record */
int deleteMaintenance(const User *loggedInUser)
{
    FILE *fp;
    FILE *temp;
    MaintenanceReport report;
    char maintenanceId[MAX_ID];
    int found = 0;

    if (!isAdmin(loggedInUser))
    {
        printf("Access denied. Admin permission required.\n");
        return 0;
    }

    if (!readInput("Enter Maintenance ID to delete: ",
                   maintenanceId, MAX_ID))
        return 0;

    fp = fopen(MAINTENANCE_FILE, "rb");

    if (fp == NULL)
    {
        printf("No maintenance records available.\n");
        return 0;
    }

    temp = fopen(TEMP_FILE, "wb");

    if (temp == NULL)
    {
        printf("Unable to create temporary file.\n");
        fclose(fp);
        return 0;
    }

    while (fread(&report, sizeof(MaintenanceReport), 1, fp) == 1)
    {
        if (strcmp(report.maintenanceId, maintenanceId) == 0)
        {
            found = 1;
            continue;
        }

        if (fwrite(&report, sizeof(MaintenanceReport), 1, temp) != 1)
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
        printf("Maintenance record not found.\n");
        remove(TEMP_FILE);
        return 0;
    }

    if (remove(MAINTENANCE_FILE) != 0)
    {
        printf("Unable to replace maintenance file.\n");
        remove(TEMP_FILE);
        return 0;
    }

    if (rename(TEMP_FILE, MAINTENANCE_FILE) != 0)
    {
        printf("Unable to finalize maintenance deletion.\n");
        return 0;
    }

    printf("Maintenance record deleted successfully.\n");

    return 1;
}
