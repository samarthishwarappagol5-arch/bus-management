
#ifndef MAINTENANCE_H
#define MAINTENANCE_H

#include "models.h"

/* Maintenance Management Functions */

int addMaintenance(const User *loggedInUser);

void viewAllMaintenance(const User *loggedInUser);

void searchMaintenanceByBus(const User *loggedInUser);

int updateMaintenance(const User *loggedInUser);

int deleteMaintenance(const User *loggedInUser);

#endif
