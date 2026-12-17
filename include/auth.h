
#ifndef AUTH_H
#define AUTH_H

#include "models.h"

/* Authentication functions */
int login(User *loggedInUser);
void initializeUsers(void);

#endif
