#ifndef USER_MANAGEMENT_H
#define USER_MANAGEMENT_H

#include "models.h"

void userManagementMenu(const User *loggedInUser);

int createUser(const User *loggedInUser);
int viewUsers(const User *loggedInUser);
int updateUser(const User *loggedInUser);
int changeUserStatus(const User *loggedInUser);

const char *getRoleName(UserRole role);

#endif