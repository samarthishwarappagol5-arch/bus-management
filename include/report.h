
#ifndef REPORT_H
#define REPORT_H

#include "models.h"

/* Report management menu */
void reportManagementMenu(const User *loggedInUser);

/* Individual reports */
void generateStudentReport(void);
void generateDriverBusReport(void);
void generateRouteStopReport(void);
void generateTripReport(void);
void generateFeeReport(void);
void generateComplaintReport(void);
void generateMaintenanceReport(void);
void generateAttendanceReport(void);
void generateOverallReport(void);

#endif
