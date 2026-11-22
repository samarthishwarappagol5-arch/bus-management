
#include <stdio.h>
#include <stdlib.h>

#include "../include/report.h"

/* Existing project data files */
#define STUDENT_FILE     "data/students.dat"
#define DRIVER_FILE      "data/drivers.dat"
#define BUS_FILE         "data/buses.dat"
#define STOP_FILE        "data/stops.dat"
#define ROUTE_FILE       "data/routes.dat"
#define TRIP_FILE        "data/trips.dat"
#define ALLOCATION_FILE  "data/allocations.dat"
#define ATTENDANCE_FILE  "data/attendance.dat"
#define FEES_FILE        "data/fees.dat"
#define COMPLAINT_FILE   "data/complaints.dat"
#define MAINTENANCE_FILE "data/maintenance.dat"

/* Read menu choice safely */
static int readChoice(void)
{
    char input[32];
    char *end;
    long choice;

    if (fgets(input, sizeof(input), stdin) == NULL)
        return -1;

    choice = strtol(input, &end, 10);

    if (end == input)
        return -1;

    while (*end == ' ' || *end == '\t' ||
           *end == '\n' || *end == '\r')
        end++;

    if (*end != '\0')
        return -1;

    return (int)choice;
}

/* Count records in a binary file */
static long countRecords(const char *fileName, size_t recordSize)
{
    FILE *fp;
    long count = 0;
    char buffer[sizeof(MaintenanceReport)];

    fp = fopen(fileName, "rb");

    if (fp == NULL)
        return 0;

    /*
       Read records using a buffer large enough for all
       structures used by this report module.
    */
    if (recordSize > sizeof(buffer))
    {
        fclose(fp);
        return -1;
    }

    while (fread(buffer, recordSize, 1, fp) == 1)
        count++;

    fclose(fp);
    return count;
}

/* 1. Student report */
void generateStudentReport(void)
{
    FILE *fp;
    Student student;

    int total = 0;
    int active = 0;
    int inactive = 0;

    fp = fopen(STUDENT_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nUnable to open student data file.\n");
        return;
    }

    printf("\n========== STUDENT REPORT ==========\n");

    while (fread(&student, sizeof(Student), 1, fp) == 1)
    {
        total++;

        if (student.active)
            active++;
        else
            inactive++;
    }

    fclose(fp);

    printf("Total Students   : %d\n", total);
    printf("Active Students  : %d\n", active);
    printf("Inactive Students: %d\n", inactive);
}

/* 2. Driver and bus report */
void generateDriverBusReport(void)
{
    FILE *fp;
    Driver driver;
    Bus bus;

    int totalDrivers = 0;
    int activeDrivers = 0;
    int totalBuses = 0;
    int activeBuses = 0;

    fp = fopen(DRIVER_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&driver, sizeof(Driver), 1, fp) == 1)
        {
            totalDrivers++;

            if (driver.active)
                activeDrivers++;
        }

        fclose(fp);
    }
    else
    {
        printf("\nUnable to open driver data file.\n");
    }

    fp = fopen(BUS_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&bus, sizeof(Bus), 1, fp) == 1)
        {
            totalBuses++;

            if (bus.active)
                activeBuses++;
        }

        fclose(fp);
    }
    else
    {
        printf("\nUnable to open bus data file.\n");
    }

    printf("\n====== DRIVER AND BUS REPORT ======\n");

    printf("\nDriver Details\n");
    printf("Total Drivers : %d\n", totalDrivers);
    printf("Active Drivers: %d\n", activeDrivers);

    printf("\nBus Details\n");
    printf("Total Buses   : %d\n", totalBuses);
    printf("Active Buses  : %d\n", activeBuses);
}

/* 3. Route and stop report */
void generateRouteStopReport(void)
{
    FILE *fp;
    Route route;
    Stop stop;

    int totalRoutes = 0;
    int activeRoutes = 0;
    int totalStops = 0;

    fp = fopen(ROUTE_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&route, sizeof(Route), 1, fp) == 1)
        {
            totalRoutes++;

            if (route.active)
                activeRoutes++;
        }

        fclose(fp);
    }
    else
    {
        printf("\nUnable to open route data file.\n");
    }

    fp = fopen(STOP_FILE, "rb");

    if (fp != NULL)
    {
        while (fread(&stop, sizeof(Stop), 1, fp) == 1)
            totalStops++;

        fclose(fp);
    }
    else
    {
        printf("\nUnable to open stop data file.\n");
    }

    printf("\n======= ROUTE AND STOP REPORT =======\n");
    printf("Total Routes : %d\n", totalRoutes);
    printf("Active Routes: %d\n", activeRoutes);
    printf("Total Stops  : %d\n", totalStops);
}

/* 4. Trip report */
void generateTripReport(void)
{
    FILE *fp;
    Trip trip;

    int total = 0;
    int scheduled = 0;
    int onRoute = 0;
    int delayed = 0;
    int arrived = 0;

    fp = fopen(TRIP_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nUnable to open trip data file.\n");
        return;
    }

    while (fread(&trip, sizeof(Trip), 1, fp) == 1)
    {
        total++;

        switch (trip.status)
        {
            case SCHEDULED:
                scheduled++;
                break;

            case ON_ROUTE:
                onRoute++;
                break;

            case DELAYED:
                delayed++;
                break;

            case ARRIVED:
                arrived++;
                break;

            default:
                break;
        }
    }

    fclose(fp);

    printf("\n========== TRIP REPORT ==========\n");
    printf("Total Trips       : %d\n", total);
    printf("Scheduled Trips   : %d\n", scheduled);
    printf("Trips On Route    : %d\n", onRoute);
    printf("Delayed Trips     : %d\n", delayed);
    printf("Arrived Trips     : %d\n", arrived);
}

/* 5. Fee report */
void generateFeeReport(void)
{
    FILE *fp;
    FeeRecord fee;

    int totalRecords = 0;
    int paidRecords = 0;
    int pendingRecords = 0;

    double totalAmount = 0.0;
    double paidAmount = 0.0;
    double pendingAmount = 0.0;

    fp = fopen(FEES_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nUnable to open fee data file.\n");
        return;
    }

    while (fread(&fee, sizeof(FeeRecord), 1, fp) == 1)
    {
        totalRecords++;
        totalAmount += fee.amount;

        if (fee.status == FEE_PAID)
        {
            paidRecords++;
            paidAmount += fee.amount;
        }
        else if (fee.status == FEE_PENDING)
        {
            pendingRecords++;
            pendingAmount += fee.amount;
        }
    }

    fclose(fp);

    printf("\n========== FEE REPORT ==========\n");
    printf("Total Fee Records : %d\n", totalRecords);
    printf("Paid Records      : %d\n", paidRecords);
    printf("Pending Records   : %d\n", pendingRecords);

    printf("\nTotal Fee Amount  : Rs. %.2f\n", totalAmount);
    printf("Paid Fee Amount   : Rs. %.2f\n", paidAmount);
    printf("Pending Fee Amount: Rs. %.2f\n", pendingAmount);
}

/* 6. Complaint report */
void generateComplaintReport(void)
{
    FILE *fp;
    Complaint complaint;

    int total = 0;
    int open = 0;
    int resolved = 0;

    fp = fopen(COMPLAINT_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nUnable to open complaint data file.\n");
        return;
    }

    while (fread(&complaint, sizeof(Complaint), 1, fp) == 1)
    {
        total++;

        if (complaint.status == COMPLAINT_OPEN)
            open++;
        else if (complaint.status == COMPLAINT_RESOLVED)
            resolved++;
    }

    fclose(fp);

    printf("\n======== COMPLAINT REPORT ========\n");
    printf("Total Complaints   : %d\n", total);
    printf("Open Complaints    : %d\n", open);
    printf("Resolved Complaints: %d\n", resolved);
}

/* 7. Maintenance report */
void generateMaintenanceReport(void)
{
    FILE *fp;
    MaintenanceReport maintenance;

    int total = 0;

    fp = fopen(MAINTENANCE_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nUnable to open maintenance data file.\n");
        return;
    }

    printf("\n======= MAINTENANCE REPORT =======\n");

    while (fread(&maintenance, sizeof(MaintenanceReport), 1, fp) == 1)
    {
        total++;

        printf("\nMaintenance ID: %s\n", maintenance.maintenanceId);
        printf("Bus ID        : %s\n", maintenance.busId);
        printf("Description   : %s\n", maintenance.description);
        printf("Date          : %s\n", maintenance.date);
    }

    fclose(fp);

    printf("\nTotal Maintenance Records: %d\n", total);
}

/* 8. Attendance report */
void generateAttendanceReport(void)
{
    FILE *fp;
    Attendance attendance;

    int total = 0;
    int present = 0;
    int absent = 0;

    fp = fopen(ATTENDANCE_FILE, "rb");

    if (fp == NULL)
    {
        printf("\nUnable to open attendance data file.\n");
        return;
    }

    while (fread(&attendance, sizeof(Attendance), 1, fp) == 1)
    {
        total++;

        if (attendance.status == PRESENT)
            present++;
        else if (attendance.status == ABSENT)
            absent++;
    }

    fclose(fp);

    printf("\n======= ATTENDANCE REPORT =======\n");
    printf("Total Attendance Records: %d\n", total);
    printf("Present Records         : %d\n", present);
    printf("Absent Records          : %d\n", absent);
}

/* 9. Overall transport report */
void generateOverallReport(void)
{
    printf("\n======= OVERALL TRANSPORT REPORT =======\n");

    printf("\nStudent Records    : %ld",
           countRecords(STUDENT_FILE, sizeof(Student)));

    printf("\nDriver Records     : %ld",
           countRecords(DRIVER_FILE, sizeof(Driver)));

    printf("\nBus Records        : %ld",
           countRecords(BUS_FILE, sizeof(Bus)));

    printf("\nRoute Records      : %ld",
           countRecords(ROUTE_FILE, sizeof(Route)));

    printf("\nStop Records       : %ld",
           countRecords(STOP_FILE, sizeof(Stop)));

    printf("\nTrip Records       : %ld",
           countRecords(TRIP_FILE, sizeof(Trip)));

    printf("\nAllocation Records : %ld",
           countRecords(ALLOCATION_FILE, sizeof(StudentAllocation)));

    printf("\nAttendance Records : %ld",
           countRecords(ATTENDANCE_FILE, sizeof(Attendance)));

    printf("\nFee Records        : %ld",
           countRecords(FEES_FILE, sizeof(FeeRecord)));

    printf("\nComplaint Records  : %ld",
           countRecords(COMPLAINT_FILE, sizeof(Complaint)));

    printf("\nMaintenance Records: %ld\n",
           countRecords(MAINTENANCE_FILE, sizeof(MaintenanceReport)));
}

/* Report management menu */
void reportManagementMenu(const User *loggedInUser)
{
    int choice;

    if (loggedInUser == NULL)
    {
        printf("\nInvalid user.\n");
        return;
    }

    if (loggedInUser->role != TRANSPORT_ADMIN &&
        loggedInUser->role != SUPER_ADMIN)
    {
        printf("\nAccess denied! Only administrators can view reports.\n");
        return;
    }

    do
    {
        printf("\n====================================\n");
        printf("          REPORT MANAGEMENT\n");
        printf("====================================\n");
        printf("1. Student Report\n");
        printf("2. Driver and Bus Report\n");
        printf("3. Route and Stop Report\n");
        printf("4. Trip Report\n");
        printf("5. Fee Report\n");
        printf("6. Complaint Report\n");
        printf("7. Maintenance Report\n");
        printf("8. Attendance Report\n");
        printf("9. Overall Transport Report\n");
        printf("0. Back to Main Menu\n");
        printf("------------------------------------\n");
        printf("Enter your choice: ");

        choice = readChoice();

        switch (choice)
        {
            case 1:
                generateStudentReport();
                break;

            case 2:
                generateDriverBusReport();
                break;

            case 3:
                generateRouteStopReport();
                break;

            case 4:
                generateTripReport();
                break;

            case 5:
                generateFeeReport();
                break;

            case 6:
                generateComplaintReport();
                break;

            case 7:
                generateMaintenanceReport();
                break;

            case 8:
                generateAttendanceReport();
                break;

            case 9:
                generateOverallReport();
                break;

            case 0:
                printf("\nReturning to main menu...\n");
                break;

            default:
                printf("\nInvalid choice. Please try again.\n");
        }

    } while (choice != 0);
}
