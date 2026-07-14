#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>

#include "protocol.h"

int main(void)
{
    int clientSocket;
    struct sockaddr_in serverAddress;

    LoginRequest login;
    char buffer[BUFFER_SIZE];

    /* Create socket */
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    /* Configure server address */
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr);

    /* Connect to server */
    if (connect(clientSocket,
                (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0)
    {
        perror("Connection failed");
        close(clientSocket);
        exit(EXIT_FAILURE);
    }

    printf("Connected to server.\n");

    /* Login */
    memset(&login, 0, sizeof(login));

    printf("Username: ");
    scanf("%49s", login.username);

    printf("Password: ");
    scanf("%49s", login.password);

    getchar();      /* Remove newline */

    if (!send_all(clientSocket, &login, sizeof(login)))
    {
        printf("Failed to send login request.\n");
        close(clientSocket);
        return EXIT_FAILURE;
    }

    memset(buffer, 0, sizeof(buffer));

    if (!recv_all(clientSocket, buffer, BUFFER_SIZE))
    {
        printf("Server disconnected.\n");
        close(clientSocket);
        return EXIT_FAILURE;
    }

    printf("%s\n", buffer);

    if (strcmp(buffer, AUTH_SUCCESS) != 0)
    {
        close(clientSocket);
        return 0;
    }

    printf("Authenticated.\n");

    fd_set readfds;

    while (1)
    {
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(clientSocket, &readfds);

        int maxfd =
            (STDIN_FILENO > clientSocket)
            ? STDIN_FILENO
            : clientSocket;

        if (select(maxfd + 1,
                   &readfds,
                   NULL,
                   NULL,
                   NULL) < 0)
        {
            perror("select");
            break;
        }

        /* User types something */
        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            memset(buffer, 0, sizeof(buffer));

            if (fgets(buffer,
                      sizeof(buffer),
                      stdin) == NULL)
            {
                break;
            }

            if (!send_all(clientSocket,
                          buffer,
                          BUFFER_SIZE))
            {
                printf("Connection lost.\n");
                break;
            }
        }

        /* Server sends output */
        if (FD_ISSET(clientSocket, &readfds))
        {
            memset(buffer, 0, sizeof(buffer));

            if (!recv_all(clientSocket,
                          buffer,
                          BUFFER_SIZE))
            {
                printf("\nServer disconnected.\n");
                break;
            }

            printf("%s", buffer);
            fflush(stdout);
        }
    }

    close(clientSocket);

    return 0;
}