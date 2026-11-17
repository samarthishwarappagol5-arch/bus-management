
#include <stdio.h>
#include "../include/auth.h"

int main(void)
{
    User loggedInUser;
    int choice;

    initializeUsers();

    while (1)
    {
        printf(" SMART COLLEGE BUS MANAGEMENT\n");
        printf("1. Login\n");
        printf("0. Exit\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Invalid input.\n");
            return 1;
        }

        if (choice == 0)
        {
            printf("Thank you for using the system!\n");
            break;
        }
        else if (choice == 1)
        {
            if (login(&loggedInUser))
            {
                printf("\nLogged in as: ");

                switch (loggedInUser.role)
                {
                    case STUDENT:
                        printf("Student\n");
                        break;

                    case DRIVER:
                        printf("Driver\n");
                        break;

                    case TRANSPORT_ADMIN:
                        printf("Transport Admin\n");
                        break;

                    case SUPER_ADMIN:
                        printf("Super Admin\n");
                        break;

                    default:
                        printf("Unknown Role\n");
                }
            }
        }
        else
        {
            printf("Invalid choice. Try again.\n");
        }
    }

    return 0;
}
