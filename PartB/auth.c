#include <stdio.h>
#include <string.h>

#include "auth.h"

int authenticate(const char *username, const char *password)
{
    FILE *file;
    char line[100];
    char storedUsername[50];
    char storedPassword[50];

    file = fopen("users.txt", "r");

    if (file == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (sscanf(line, "%49[^:]:%49s", storedUsername, storedPassword) == 2)
        {
            if (strcmp(username, storedUsername) == 0 &&
                strcmp(password, storedPassword) == 0)
            {
                fclose(file);
                return 1;
            }
        }
    }

    fclose(file);
    return 0;
}