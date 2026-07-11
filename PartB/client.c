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
    int bytesReceived;

    struct sockaddr_in serverAddress;

    LoginRequest login;
    char buffer[OUTPUT_SIZE];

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

    /* Connect */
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
    printf("Username: ");
    scanf("%49s", login.username);

    printf("Password: ");
    scanf("%49s", login.password);

    getchar();      /* remove newline */

    send(clientSocket,
         &login,
         sizeof(login),
         0);

    memset(buffer, 0, sizeof(buffer));

    bytesReceived = recv(clientSocket,
                         buffer,
                         sizeof(buffer) - 1,
                         0);

    if (bytesReceived <= 0)
    {
        printf("Server closed connection.\n");
        close(clientSocket);
        return 0;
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

        int maxfd = (STDIN_FILENO > clientSocket)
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

        /* Keyboard input */
        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            memset(buffer, 0, sizeof(buffer));

            if (fgets(buffer, sizeof(buffer), stdin) == NULL)
            {
                break;
            }

            send(clientSocket,
                 buffer,
                 strlen(buffer),
                 0);
        }

        /* Server output */
        if (FD_ISSET(clientSocket, &readfds))
        {
            memset(buffer, 0, sizeof(buffer));

            bytesReceived = recv(clientSocket,
                                 buffer,
                                 sizeof(buffer) - 1,
                                 0);

            if (bytesReceived <= 0)
            {
                printf("\nServer disconnected.\n");
                break;
            }

            buffer[bytesReceived] = '\0';

            printf("%s", buffer);
            fflush(stdout);
        }
    }

    close(clientSocket);

    return 0;
}