#include <stdio.h>
#include <string.h>

#include "auth.h"

int authenticate(const char *username, const char *password)
{
    FILE *file;
    char line[128];
    char storedUsername[50];
    char storedPassword[50];

    /* open user account file */
    file = fopen("users.txt", "r");

    if (file == NULL)
    {
        perror("users.txt");
        return 0;
    }

    /* check each username and password */
    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (sscanf(line, "%49[^:]:%49s", storedUsername, storedPassword) == 2)
        {
            /* compare credentials */
            if (strcmp(username, storedUsername) == 0 &&
                strcmp(password, storedPassword) == 0)
            {
                fclose(file);
                return 1;
            }
        }
    }

    /* no matching account found */
    fclose(file);
    return 0;
}