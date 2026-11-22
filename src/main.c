
#include <stdio.h>

#include "../include/auth.h"
#include "../include/module2.h"
#include "../include/module3.h"
#include "../include/module4.h"
#include "../include/module5.h"
#include "../include/module6.h"
#include "../include/studem.h"
#include "../include/fees.h"
#include "../include/models.h"

int main(void)
{
    User loggedInUser;
    int choice;

    initializeUsers();

    while (1)
    {
        printf("\n====================================\n");
        printf(" SMART COLLEGE BUS MANAGEMENT\n");
        printf("====================================\n");
        printf("1. Login\n");
        printf("0. Exit\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1)
        {
            printf("Invalid input.\n");

            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF)
            {
                /* Clear input buffer */
            }

            continue;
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
                        break;
                }

                /* Clear input buffer */
                int ch;
                while ((ch = getchar()) != '\n' && ch != EOF)
                {
                    /* Clear input buffer */
                }

                /* Super Admin: User and Role Management */
                if (loggedInUser.role == SUPER_ADMIN)
                {
                    module2Menu(loggedInUser.role);
                }

                /* Super Admin and Transport Admin modules */
                if (loggedInUser.role == SUPER_ADMIN ||
                    loggedInUser.role == TRANSPORT_ADMIN)
                {
                    module3Menu(loggedInUser.role);
                    module4Menu(loggedInUser.role);
                    module5Menu(loggedInUser.role);
                    module6Menu(loggedInUser.role);

                    /* Student Management */
                    studentManagementMenu(&loggedInUser);

                    /* Fees Management */
                    feesManagementMenu(&loggedInUser);
                }

                /* Student access */
                else if (loggedInUser.role == STUDENT)
                {
                    studentManagementMenu(&loggedInUser);

                    /* Fees Management */
                    feesManagementMenu(&loggedInUser);
                }

                /* Driver access */
                else if (loggedInUser.role == DRIVER)
                {
                    printf("Driver module will be available here.\n");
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
