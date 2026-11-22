
#ifndef STUDENT_MANAGEMENT_H
#define STUDENT_MANAGEMENT_H

#include "models.h"

void studentManagementMenu(const User *loggedInUser);

int addStudent(const User *loggedInUser);
int viewStudents(const User *loggedInUser);
int searchStudent(const User *loggedInUser);
int updateStudent(const User *loggedInUser);
int changeStudentStatus(const User *loggedInUser);
int viewMyStudentProfile(const User *loggedInUser);

#endif
