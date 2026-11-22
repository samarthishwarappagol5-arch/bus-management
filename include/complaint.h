
#ifndef COMPLAINT_H
#define COMPLAINT_H

#include "models.h"

/* Complaint Management Functions */

int submitComplaint(const User *loggedInUser);

void viewAllComplaints(const User *loggedInUser);

void viewMyComplaints(const User *loggedInUser);

int updateComplaintStatus(const User *loggedInUser);

int deleteComplaint(const User *loggedInUser);

#endif
