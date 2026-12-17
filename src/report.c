#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/report.h"

#define STUDENT_FILE     "data/students.dat"
#define USER_FILE        "data/users.dat"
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

static int readChoice(void)
{
    char input[32], *end;
    long value;
    if (!fgets(input, sizeof input, stdin)) return -1;
    value = strtol(input, &end, 10);
    if (end == input) return -1;
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') ++end;
    return *end == '\0' ? (int)value : -1;
}

static void printTitle(const char *title)
{
    puts("\n============================================================");
    printf("  %s\n", title);
    puts("============================================================");
}

static void printRecord(const char *kind, const char *id)
{
    puts("\n------------------------------------------------------------");
    printf("%s: %s\n", kind, id);
}

static void printField(const char *label, const char *value)
{
    printf("  %-18s : %s\n", label, value);
}

static void lookupUserName(const char *userId, char *name, size_t size)
{
    FILE *fp = fopen(USER_FILE, "rb");
    User user;
    snprintf(name, size, "Unknown");
    if (!fp) return;
    while (fread(&user, sizeof user, 1, fp) == 1)
        if (!strcmp(user.userId, userId))
        {
            snprintf(name, size, "%s", user.name);
            fclose(fp);
            return;
        }
    fclose(fp);
}

static void studentLabel(const char *studentId, char *label, size_t size)
{
    FILE *fp = fopen(STUDENT_FILE, "rb");
    Student student;
    char name[MAX_NAME];
    snprintf(label, size, "%s", studentId);
    if (!fp) return;
    while (fread(&student, sizeof student, 1, fp) == 1)
        if (!strcmp(student.studentId, studentId))
        {
            fclose(fp);
            lookupUserName(student.userId, name, sizeof name);
            snprintf(label, size, "%s (%s)", studentId, name);
            return;
        }
    fclose(fp);
}

static void driverLabel(const char *driverId, char *label, size_t size)
{
    FILE *fp = fopen(DRIVER_FILE, "rb");
    Driver driver;
    char name[MAX_NAME];
    snprintf(label, size, "%s", driverId);
    if (!fp) return;
    while (fread(&driver, sizeof driver, 1, fp) == 1)
        if (!strcmp(driver.driverId, driverId))
        {
            fclose(fp);
            lookupUserName(driver.userId, name, sizeof name);
            snprintf(label, size, "%s (%s)", driverId, name);
            return;
        }
    fclose(fp);
}

static void busDetails(const char *busId, char *details, size_t size)
{
    FILE *fp = fopen(BUS_FILE, "rb");
    Bus bus;
    snprintf(details, size, "%s (details unavailable)", busId);
    if (!fp) return;
    while (fread(&bus, sizeof bus, 1, fp) == 1)
        if (!strcmp(bus.busId, busId))
        {
            snprintf(details, size, "%s, registration %s, capacity %d, %s",
                     bus.busId, bus.registrationNo, bus.capacity,
                     bus.active ? "Active" : "Inactive");
            fclose(fp);
            return;
        }
    fclose(fp);
}

static void routeName(const char *routeId, char *name, size_t size)
{
    FILE *fp = fopen(ROUTE_FILE, "rb");
    Route route;
    snprintf(name, size, "%s", routeId);
    if (!fp) return;
    while (fread(&route, sizeof route, 1, fp) == 1)
        if (!strcmp(route.routeId, routeId))
        {
            snprintf(name, size, "%s (%s)", route.routeId, route.routeName);
            fclose(fp);
            return;
        }
    fclose(fp);
}

static void stopName(const char *stopId, char *name, size_t size)
{
    FILE *fp = fopen(STOP_FILE, "rb");
    Stop stop;
    snprintf(name, size, "%s", stopId);
    if (!fp) return;
    while (fread(&stop, sizeof stop, 1, fp) == 1)
        if (!strcmp(stop.stopId, stopId))
        {
            snprintf(name, size, "%s (%s)", stop.stopId, stop.stopName);
            fclose(fp);
            return;
        }
    fclose(fp);
}

static const char *tripStatus(TripStatus status)
{
    switch (status)
    {
        case SCHEDULED: return "Scheduled";
        case ON_ROUTE: return "On route";
        case DELAYED: return "Delayed";
        case ARRIVED: return "Arrived";
        default: return "Unknown";
    }
}

static void printAllocatedStudents(const char *busId, const char *routeId)
{
    FILE *fp = fopen(ALLOCATION_FILE, "rb");
    StudentAllocation allocation;
    int found = 0;
    if (!fp) { puts("      (Allocation file is unavailable.)"); return; }
    while (fread(&allocation, sizeof allocation, 1, fp) == 1)
        if (!strcmp(allocation.busId, busId) &&
            !strcmp(allocation.routeId, routeId))
        {
            char student[2 * MAX_NAME + MAX_ID + 8], stop[2 * MAX_NAME + MAX_ID + 8];
            studentLabel(allocation.studentId, student, sizeof student);
            stopName(allocation.stopId, stop, sizeof stop);
            printRecord("Allocated student", allocation.allocationId);
            printField("Student", student);
            printField("Pickup stop", stop);
            printField("Status", allocation.active ? "Active" : "Inactive");
            found = 1;
        }
    if (!found) puts("      No students are allocated to this bus and route.");
    fclose(fp);
}

static void printRouteStops(const Route *route)
{
    int i;
    if (route->numberOfStops <= 0) { puts("  Stops: none"); return; }
    puts("  Ordered stops:");
    for (i = 0; i < route->numberOfStops && i < MAX_STOPS_PER_ROUTE; ++i)
    {
        char stop[2 * MAX_NAME + MAX_ID + 8];
        stopName(route->stopIds[i], stop, sizeof stop);
        printf("    %d. %s\n", i + 1, stop);
    }
}

void generateStudentReport(void)
{
    FILE *fp = fopen(STUDENT_FILE, "rb");
    Student student;
    int count = 0;
    printTitle("STUDENT REPORT");
    if (!fp) { puts("No student records are available."); return; }
    while (fread(&student, sizeof student, 1, fp) == 1)
    {
        char name[MAX_NAME];
        FILE *allocFp;
        StudentAllocation allocation;
        int allocations = 0;
        lookupUserName(student.userId, name, sizeof name);
        printRecord("Student record", student.studentId);
        printField("Name", name);
        printField("User ID", student.userId);
        printField("Department", student.department);
        { char value[16]; snprintf(value, sizeof value, "%d", student.semester); printField("Semester", value); }
        printField("Phone", student.phone);
        printField("Status", student.active ? "Active" : "Inactive");
        allocFp = fopen(ALLOCATION_FILE, "rb");
        if (allocFp)
        {
            while (fread(&allocation, sizeof allocation, 1, allocFp) == 1)
                if (!strcmp(allocation.studentId, student.studentId))
                {
                    char bus[128], route[2 * MAX_NAME + MAX_ID + 8], stop[2 * MAX_NAME + MAX_ID + 8];
                    busDetails(allocation.busId, bus, sizeof bus);
                    routeName(allocation.routeId, route, sizeof route);
                    stopName(allocation.stopId, stop, sizeof stop);
                    printRecord("Bus allocation", allocation.allocationId);
                    printField("Bus", bus);
                    printField("Route", route);
                    printField("Pickup stop", stop);
                    printField("Status", allocation.active ? "Active" : "Inactive");
                    allocations++;
                }
            fclose(allocFp);
        }
        if (!allocations) puts("  Bus allocation: none");
        count++;
    }
    fclose(fp);
    if (!count) puts("No student records are available.");
}

void generateDriverBusReport(void)
{
    FILE *fp = fopen(DRIVER_FILE, "rb");
    Driver driver;
    int count = 0;
    printTitle("DRIVER, BUS, ROUTE AND STUDENT REPORT");
    if (!fp) { puts("No driver records are available."); return; }
    while (fread(&driver, sizeof driver, 1, fp) == 1)
    {
        char name[MAX_NAME];
        FILE *tripFp;
        Trip trip;
        int assigned = 0;
        lookupUserName(driver.userId, name, sizeof name);
        printRecord("Driver", driver.driverId);
        printField("Name", name);
        printField("User ID", driver.userId);
        printField("License", driver.licenseNo);
        printField("Phone", driver.phone);
        printField("Status", driver.active ? "Active" : "Inactive");
        tripFp = fopen(TRIP_FILE, "rb");
        if (tripFp)
        {
            while (fread(&trip, sizeof trip, 1, tripFp) == 1)
                if (!strcmp(trip.driverId, driver.driverId))
                {
                    char bus[128], route[2 * MAX_NAME + MAX_ID + 8];
                    busDetails(trip.busId, bus, sizeof bus);
                    routeName(trip.routeId, route, sizeof route);
                    printRecord("Assignment / trip", trip.tripId);
                    printField("Bus", bus);
                    printField("Route", route);
                    { char value[MAX_DATE + MAX_TIME + 2]; snprintf(value, sizeof value, "%s %s", trip.date, trip.time); printField("Date / time", value); }
                    printField("Trip status", tripStatus(trip.status));
                    printAllocatedStudents(trip.busId, trip.routeId);
                    assigned++;
                }
            fclose(tripFp);
        }
        if (!assigned) puts("  Bus/route assignment: none recorded in trips.");
        count++;
    }
    fclose(fp);
    if (!count) puts("No driver records are available.");

    fp = fopen(BUS_FILE, "rb");
    if (!fp) { puts("\nNo bus records are available."); return; }
    {
        Bus bus;
        printTitle("BUS RECORDS");
        while (fread(&bus, sizeof bus, 1, fp) == 1)
        {
            FILE *tripFp = fopen(TRIP_FILE, "rb");
            Trip trip;
            int used = 0;
            char capacity[24];
            printRecord("Bus", bus.busId);
            printField("Registration", bus.registrationNo);
            snprintf(capacity, sizeof capacity, "%d", bus.capacity);
            printField("Capacity", capacity);
            printField("Status", bus.active ? "Active" : "Inactive");
            if (tripFp)
            {
                while (fread(&trip, sizeof trip, 1, tripFp) == 1)
                    if (!strcmp(trip.busId, bus.busId))
                    {
                        char driverName[2 * MAX_NAME + MAX_ID + 8], route[2 * MAX_NAME + MAX_ID + 8];
                        driverLabel(trip.driverId, driverName, sizeof driverName);
                        routeName(trip.routeId, route, sizeof route);
                        printRecord("Assignment / trip", trip.tripId);
                        printField("Driver", driverName);
                        printField("Route", route);
                        { char value[MAX_DATE + MAX_TIME + 2]; snprintf(value, sizeof value, "%s %s", trip.date, trip.time); printField("Date / time", value); }
                        printField("Trip status", tripStatus(trip.status));
                        printAllocatedStudents(trip.busId, trip.routeId);
                        used++;
                    }
                fclose(tripFp);
            }
            if (!used) puts("  No trip or driver assignment recorded.");
        }
    }
    fclose(fp);
}

void generateRouteStopReport(void)
{
    FILE *fp = fopen(ROUTE_FILE, "rb");
    Route route;
    int count = 0;
    printTitle("ROUTE AND STOP REPORT");
    if (!fp) { puts("No route records are available."); return; }
    while (fread(&route, sizeof route, 1, fp) == 1)
    {
        FILE *tripFp;
        Trip trip;
        int trips = 0;
        printRecord("Route", route.routeId);
        printField("Name", route.routeName);
        printField("Status", route.active ? "Active" : "Inactive");
        printRouteStops(&route);
        tripFp = fopen(TRIP_FILE, "rb");
        if (tripFp)
        {
            while (fread(&trip, sizeof trip, 1, tripFp) == 1)
                if (!strcmp(trip.routeId, route.routeId))
                {
                    char bus[128], driver[2 * MAX_NAME + MAX_ID + 8];
                    busDetails(trip.busId, bus, sizeof bus);
                    driverLabel(trip.driverId, driver, sizeof driver);
                    printRecord("Trip on route", trip.tripId);
                    { char value[MAX_DATE + MAX_TIME + 2]; snprintf(value, sizeof value, "%s %s", trip.date, trip.time); printField("Date / time", value); }
                    printField("Driver", driver);
                    printField("Bus", bus);
                    printField("Status", tripStatus(trip.status));
                    printAllocatedStudents(trip.busId, trip.routeId);
                    trips++;
                }
            fclose(tripFp);
        }
        if (!trips) puts("      Trips on route: none");
        count++;
    }
    fclose(fp);
    if (!count) puts("No route records are available.");

    fp = fopen(STOP_FILE, "rb");
    if (fp)
    {
        Stop stop;
        printTitle("ALL STOP RECORDS");
        while (fread(&stop, sizeof stop, 1, fp) == 1)
        {
            printRecord("Stop", stop.stopId);
            printField("Name", stop.stopName);
        }
        fclose(fp);
    }
    else puts("No stop records are available.");
}

void generateTripReport(void)
{
    FILE *fp = fopen(TRIP_FILE, "rb");
    Trip trip;
    int count = 0;
    printTitle("TRIP REPORT");
    if (!fp) { puts("No trip records are available."); return; }
    while (fread(&trip, sizeof trip, 1, fp) == 1)
    {
        char driver[2 * MAX_NAME + MAX_ID + 8], bus[128], route[2 * MAX_NAME + MAX_ID + 8];
        driverLabel(trip.driverId, driver, sizeof driver);
        busDetails(trip.busId, bus, sizeof bus);
        routeName(trip.routeId, route, sizeof route);
        printRecord("Trip", trip.tripId);
        printField("Date", trip.date);
        printField("Time", trip.time);
        printField("Status", tripStatus(trip.status));
        printField("Driver", driver);
        printField("Bus", bus);
        printField("Route", route);
        printAllocatedStudents(trip.busId, trip.routeId);
        count++;
    }
    fclose(fp);
    if (!count) puts("No trip records are available.");
}

void generateFeeReport(void)
{
    FILE *fp = fopen(FEES_FILE, "rb");
    FeeRecord fee;
    int count = 0;
    double total = 0.0, paid = 0.0, pending = 0.0;
    printTitle("FEE REPORT");
    if (!fp) { puts("No fee records are available."); return; }
    while (fread(&fee, sizeof fee, 1, fp) == 1)
    {
        char student[2 * MAX_NAME + MAX_ID + 8];
        studentLabel(fee.studentId, student, sizeof student);
        printRecord("Fee record", fee.feeId);
        printField("Student", student);
        { char value[16]; snprintf(value, sizeof value, "%d", fee.semester); printField("Semester", value); }
        printField("Academic year", fee.academicYear);
        { char value[40]; snprintf(value, sizeof value, "Rs. %.2f", fee.amount); printField("Amount", value); }
        printField("Status", fee.status == FEE_PAID ? "Paid" : "Pending");
        printField("Payment date", fee.paymentDate[0] ? fee.paymentDate : "Not paid");
        total += fee.amount;
        if (fee.status == FEE_PAID) paid += fee.amount; else pending += fee.amount;
        count++;
    }
    fclose(fp);
    puts("\nFEE TOTALS");
    printf("  Records : %d\n  Total   : Rs. %.2f\n  Paid    : Rs. %.2f\n  Pending : Rs. %.2f\n",
           count, total, paid, pending);
    if (!count) puts("No fee records are available.");
}

void generateComplaintReport(void)
{
    FILE *fp = fopen(COMPLAINT_FILE, "rb");
    Complaint complaint;
    int count = 0;
    printTitle("COMPLAINT REPORT");
    if (!fp) { puts("No complaint records are available."); return; }
    while (fread(&complaint, sizeof complaint, 1, fp) == 1)
    {
        char student[2 * MAX_NAME + MAX_ID + 8];
        studentLabel(complaint.studentId, student, sizeof student);
        printRecord("Complaint", complaint.complaintId);
        printField("Student", student);
        printField("Status", complaint.status == COMPLAINT_RESOLVED ? "Resolved" : "Open");
        printField("Submitted", complaint.createdAt);
        printField("Description", complaint.complaintText);
        printField("Response", complaint.responseText[0] ? complaint.responseText : "No response yet");
        printField("Responded", complaint.respondedAt[0] ? complaint.respondedAt : "Not responded");
        count++;
    }
    fclose(fp);
    if (!count) puts("No complaint records are available.");
}

void generateMaintenanceReport(void)
{
    FILE *fp = fopen(MAINTENANCE_FILE, "rb");
    MaintenanceReport report;
    int count = 0;
    printTitle("MAINTENANCE REPORT");
    if (!fp) { puts("No maintenance records are available yet."); return; }
    while (fread(&report, sizeof report, 1, fp) == 1)
    {
        char bus[128];
        busDetails(report.busId, bus, sizeof bus);
        printRecord("Maintenance record", report.maintenanceId);
        printField("Bus", bus);
        printField("Date", report.date);
        printField("Description", report.description);
        count++;
    }
    fclose(fp);
    printf("\nTotal maintenance records: %d\n", count);
    if (!count) puts("No maintenance records are available yet.");
}

void generateAttendanceReport(void)
{
    FILE *fp = fopen(ATTENDANCE_FILE, "rb");
    Attendance attendance;
    int total = 0, present = 0, absent = 0;
    printTitle("ATTENDANCE REPORT");
    if (!fp) { puts("No attendance records are available."); return; }
    while (fread(&attendance, sizeof attendance, 1, fp) == 1)
    {
        char driver[2 * MAX_NAME + MAX_ID + 8];
        driverLabel(attendance.driverId, driver, sizeof driver);
        printRecord("Attendance record", attendance.attendanceId);
        printField("Driver", driver);
        printField("Date", attendance.date);
        printField("Status", attendance.status == PRESENT ? "Present" : "Absent");
        if (attendance.status == PRESENT) present++; else absent++;
        total++;
    }
    fclose(fp);
    printf("\nATTENDANCE TOTALS\n  Total   : %d\n  Present : %d\n  Absent  : %d\n", total, present, absent);
    if (!total) puts("No attendance records are available.");
}

void generateOverallReport(void)
{
    printTitle("COMPLETE TRANSPORT RECORDS");
    generateStudentReport();
    generateDriverBusReport();
    generateRouteStopReport();
    generateTripReport();
    generateFeeReport();
    generateComplaintReport();
    generateMaintenanceReport();
    generateAttendanceReport();
}

void reportManagementMenu(const User *loggedInUser)
{
    int choice;
    if (!loggedInUser || (loggedInUser->role != TRANSPORT_ADMIN && loggedInUser->role != SUPER_ADMIN))
    {
        puts("Access denied. Administrator permission required.");
        return;
    }
    do
    {
        puts("\n====================================\n          REPORT MANAGEMENT\n====================================");
        puts("1. Student Report\n2. Driver and Bus Report\n3. Route and Stop Report\n4. Trip Report\n5. Fee Report\n6. Complaint Report\n7. Maintenance Report\n8. Attendance Report\n9. Overall Detailed Report\n0. Back to Main Menu");
        printf("Enter your choice: ");
        choice = readChoice();
        switch (choice)
        {
            case 1: generateStudentReport(); break;
            case 2: generateDriverBusReport(); break;
            case 3: generateRouteStopReport(); break;
            case 4: generateTripReport(); break;
            case 5: generateFeeReport(); break;
            case 6: generateComplaintReport(); break;
            case 7: generateMaintenanceReport(); break;
            case 8: generateAttendanceReport(); break;
            case 9: generateOverallReport(); break;
            case 0: puts("Returning to main menu..."); break;
            default: puts("Invalid choice.");
        }
    } while (choice != 0);
}
