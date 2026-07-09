#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "protocol.h"
#include "auth.h"

int main()
{
    int serverSocket;
    int clientSocket;

    struct sockaddr_in serverAddress;
    struct sockaddr_in clientAddress;

    socklen_t clientLength;

    /* Create socket */
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    printf("Socket created successfully.\n");

    /* Configure server address */
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(SERVER_PORT);

    /* Bind socket */
    if (bind(serverSocket,
             (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    printf("Bind successful.\n");

    /* Listen for connections */
    if (listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", SERVER_PORT);

    /* Accept one client */
    clientLength = sizeof(clientAddress);

    clientSocket = accept(serverSocket,
                          (struct sockaddr *)&clientAddress,
                          &clientLength);

    if (clientSocket < 0)
    {
        perror("Accept failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    printf("Client connected!\n");

char username[USERNAME_SIZE];
char password[PASSWORD_SIZE];

/* Receive username */
recv(clientSocket, username, sizeof(username), 0);

/* Receive password */
recv(clientSocket, password, sizeof(password), 0);

printf("Username received: %s\n", username);
printf("Password received: %s\n", password);

/* Authenticate user */
if (authenticate(username, password))
{
    send(clientSocket, AUTH_SUCCESS, strlen(AUTH_SUCCESS) + 1, 0);
    printf("Authentication successful.\n");
}
else
{
    send(clientSocket, AUTH_FAILED, strlen(AUTH_FAILED) + 1, 0);
    printf("Authentication failed.\n");
}

    close(clientSocket);
    close(serverSocket);

    return 0;
}