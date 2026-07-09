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

    struct sockaddr_in serverAddress;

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

char username[USERNAME_SIZE];
char password[PASSWORD_SIZE];
char response[BUFFER_SIZE];

printf("Username: ");
scanf("%49s", username);

printf("Password: ");
scanf("%49s", password);

/* Send credentials */
send(clientSocket, username, strlen(username) + 1, 0);
send(clientSocket, password, strlen(password) + 1, 0);

/* Receive authentication result */
recv(clientSocket, response, sizeof(response), 0);

printf("Server response: %s\n", response);

    close(clientSocket);

    return 0;
}