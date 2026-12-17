
#ifndef MODELS_H
#define MODELS_H

/* 
   COMMON CONSTANTS
  */

#define MAX_ID 20
#define MAX_NAME 50
#define MAX_PASSWORD 30
#define MAX_REG_NO 20
#define MAX_PHONE 15
#define MAX_LICENSE_NO 25

#define MAX_STOPS_PER_ROUTE 20

#define MAX_DATE 11
#define MAX_TIME 6
#define MAX_TIMESTAMP 20

#define MAX_COMPLAINT_TEXT 250
#define MAX_RESPONSE_TEXT 250
#define MAX_DESCRIPTION 250
#define MAX_MESSAGE 250
#define MAX_ACADEMIC_YEAR 10

/* 
   1. AUTHENTICATION AND USER MANAGEMENT
  */

/* User roles */
typedef enum {
    STUDENT = 1,
    DRIVER,
    TRANSPORT_ADMIN,
    SUPER_ADMIN
} UserRole;

/* Login account for every system user */
typedef struct {
    char userId[MAX_ID];
    char name[MAX_NAME];
    char password[MAX_PASSWORD];
    UserRole role;
    int active;
    int failedattempts; 
    int locked;
} User;

/* 
   2. STUDENT MANAGEMENT
   */

/* Student information linked to a User account */
typedef struct {
    char studentId[MAX_ID];
    char userId[MAX_ID];
    char department[MAX_NAME];
    int semester;
    char phone[MAX_PHONE];
    int active;
} Student;

/* 
   3. DRIVER AND BUS MANAGEMENT
   */

/* Driver information linked to a User account */
typedef struct {
    char driverId[MAX_ID];
    char userId[MAX_ID];
    char licenseNo[MAX_LICENSE_NO];
    char phone[MAX_PHONE];
    int active;
} Driver;

/* Bus information */
typedef struct {
    char busId[MAX_ID];
    char registrationNo[MAX_REG_NO];
    int capacity;
    int active;
} Bus;

/* 
   4. ROUTE AND STOP MANAGEMENT
  */

/* Individual bus stop */
typedef struct {
    char stopId[MAX_ID];
    char stopName[MAX_NAME];
} Stop;

/* Route containing an ordered list of stop IDs */
typedef struct {
    char routeId[MAX_ID];
    char routeName[MAX_NAME];
    char stopIds[MAX_STOPS_PER_ROUTE][MAX_ID];
    int numberOfStops;
    int active;
} Route;

/* 
   5. TRIP AND BUS ALLOCATION
   */

/* Permitted trip status values */
typedef enum {
    SCHEDULED = 1,
    ON_ROUTE,
    DELAYED,
    ARRIVED
} TripStatus;

/* Trip assigned to a bus, driver and route */
typedef struct {
    char tripId[MAX_ID];
    char busId[MAX_ID];
    char driverId[MAX_ID];
    char routeId[MAX_ID];
    char date[MAX_DATE];
    char time[MAX_TIME];
    TripStatus status;
} Trip;

/* Student's bus and route allocation */
typedef struct {
    char allocationId[MAX_ID];
    char studentId[MAX_ID];
    char busId[MAX_ID];
    char routeId[MAX_ID];
    char stopId[MAX_ID];
    int active;
} StudentAllocation;

/* 
   6. TRIP STATUS AND ATTENDANCE
   */

/* Driver attendance status */
typedef enum {
    ABSENT = 0,
    PRESENT = 1
} AttendanceStatus;

/* Driver attendance record */
typedef struct {
    char attendanceId[MAX_ID];
    char driverId[MAX_ID];
    char date[MAX_DATE];
    AttendanceStatus status;
} Attendance;


/* 7. FEE MANAGEMENT */

/* Fee payment status */
typedef enum {
    FEE_PENDING = 1,
    FEE_PAID
} FeeStatus;

/* Student semester-wise transport fee record */
typedef struct {
    char feeId[MAX_ID];
    char studentId[MAX_ID];
    int semester;
    char academicYear[MAX_ACADEMIC_YEAR];
    double amount;
    FeeStatus status;
    char paymentDate[MAX_DATE];
} FeeRecord;


/* 
   8. COMPLAINT AND MAINTENANCE
   */

/* Complaint status */
typedef enum {
    COMPLAINT_OPEN = 1,
    COMPLAINT_RESOLVED
} ComplaintStatus;

/* Student complaint record */
typedef struct {
    char complaintId[MAX_ID];
    char studentId[MAX_ID];
    char complaintText[MAX_COMPLAINT_TEXT];
    char responseText[MAX_RESPONSE_TEXT];
    char createdAt[MAX_TIMESTAMP];
    char respondedAt[MAX_TIMESTAMP];
    ComplaintStatus status;
} Complaint;

/* Bus maintenance report */
typedef struct {
    char maintenanceId[MAX_ID];
    char busId[MAX_ID];
    char description[MAX_DESCRIPTION];
    char date[MAX_DATE];
} MaintenanceReport;

/* 
    NOTIFICATIONS AND REPORTS
 */

/* In-app notification */
typedef struct {
    char notificationId[MAX_ID];
    char recipientUserId[MAX_ID];
    char message[MAX_MESSAGE];
    char createdAt[MAX_TIMESTAMP];
    int isRead;
} Notification;



#endif
