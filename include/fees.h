
#ifndef FEES_H
#define FEES_H

#include "models.h"

/* Fees Management Menu */
void feesManagementMenu(const User *loggedInUser);

/* Fee Management Functions */
int addFee(const User *loggedInUser);
int viewAllFees(const User *loggedInUser);
int searchFee(const User *loggedInUser);
int payFee(const User *loggedInUser);
int viewMyFees(const User *loggedInUser);

#endif
