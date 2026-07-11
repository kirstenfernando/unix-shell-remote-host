#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

#include "protocol.h"
#include "auth.h"

/* Clean up terminated child processes */
void sigchld_handler(int sig)
{
    (void)sig;

    while (waitpid(-1, NULL, WNOHANG) > 0)
    {
        /* Reap child processes */
    }
}

int main(void)
{
    int serverSocket;
    int clientSocket;
    int n;

    struct sockaddr_in serverAddress;
    struct sockaddr_in clientAddress;
    socklen_t clientLength;

    struct sigaction sa;

    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;

    sigaction(SIGCHLD, &sa, NULL);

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

    /* Listen for incoming connections */
    if (listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", SERVER_PORT);

    while (1)
    {
        clientLength = sizeof(clientAddress);

        clientSocket = accept(serverSocket,
                              (struct sockaddr *)&clientAddress,
                              &clientLength);

        if (clientSocket < 0)
        {
            perror("Accept failed");
            continue;
        }

        printf("\nClient connected!\n");

        pid_t pid = fork();

        if (pid < 0)
        {
            perror("Fork failed");
            close(clientSocket);
            continue;
        }

        if (pid == 0)
        {
            /* Child process */

            close(serverSocket);

            LoginRequest login;

            memset(&login, 0, sizeof(login));

            /* Receive login information */
            n = recv(clientSocket,
                     &login,
                     sizeof(login),
                     0);

            if (n <= 0)
            {
                perror("Receive login failed");
                close(clientSocket);
                _exit(EXIT_FAILURE);
            }

            printf("Username: %s\n", login.username);

            /* Authenticate */
            if (!authenticate(login.username, login.password))
            {
                send(clientSocket,
                     AUTH_FAILED,
                     strlen(AUTH_FAILED) + 1,
                     0);

                printf("Authentication failed.\n");

                close(clientSocket);
                _exit(EXIT_SUCCESS);
            }

            send(clientSocket,
                 AUTH_SUCCESS,
                 strlen(AUTH_SUCCESS) + 1,
                 0);

            printf("Authentication successful.\n");

            /* Connect the socket to the shell */
            dup2(clientSocket, STDIN_FILENO);
            dup2(clientSocket, STDOUT_FILENO);
            dup2(clientSocket, STDERR_FILENO);

            close(clientSocket);

            /* Launch Part A shell */
            execl("./shell", "shell", NULL);

            perror("execl");
            _exit(EXIT_FAILURE);
        }

        /* Parent process */
        close(clientSocket);
    }

    close(serverSocket);

    return 0;
}