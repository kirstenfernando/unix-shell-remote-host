#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "protocol.h"

int main()
{
    int clientSocket;
    int bytesReceived;

    struct sockaddr_in serverAddress;

    LoginRequest login;
    char response[BUFFER_SIZE];

    /* Create socket */
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    printf("Socket created.\n");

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

    printf("Connected to server!\n");

    /* Read username and password */
    printf("Username: ");
    scanf("%49s", login.username);

    printf("Password: ");
    scanf("%49s", login.password);

    /* Send login request */
    send(clientSocket,
         &login,
         sizeof(login),
         0);

    /* Receive authentication result */
    bytesReceived = recv(clientSocket,
                         response,
                         sizeof(response),
                         0);

    if (bytesReceived <= 0)
    {
        printf("Connection closed.\n");
    }
    else
    {
        printf("Server response: %s\n", response);

        if (strcmp(response, AUTH_SUCCESS) == 0)
        {
            char command[COMMAND_SIZE];

            printf("shell> ");
            scanf(" %255[^\n]", command);

            /* Send command to server */
            send(clientSocket,
                 command,
                 strlen(command) + 1,
                 0);

            /* Clear response buffer */
            memset(response, 0, sizeof(response));

            /* Receive command output */
            bytesReceived = recv(clientSocket,
                                 response,
                                 sizeof(response),
                                 0);

            if (bytesReceived > 0)
            {
                printf("\n----- Command Output -----\n");
                printf("%s", response);
                printf("--------------------------\n");
            }
            else
            {
                printf("No response received from server.\n");
            }
        }
    }

    close(clientSocket);

    return 0;
}