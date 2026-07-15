#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>

#include <arpa/inet.h>
#include <netinet/in.h>

#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "protocol.h"
#include "auth.h"

/*----------------------------------------------------------
    Validate Port Number
----------------------------------------------------------*/

static int valid_port(const char *portString)
{
    char *endptr;
    long port;

    port = strtol(portString, &endptr, 10);

    if (*endptr != '\0')
        return 0;

    if (port < 1 || port > 65535)
        return 0;

    return 1;
}

/*----------------------------------------------------------
    SIGCHLD Handler
----------------------------------------------------------*/

void sigchld_handler(int sig)
{
    (void)sig;

    while (waitpid(-1, NULL, WNOHANG) > 0)
    {
        /* reap children */
    }
}

/*----------------------------------------------------------
    SIGPIPE Handler
----------------------------------------------------------*/

void sigpipe_handler(int sig)
{
    (void)sig;
}

/*----------------------------------------------------------
    Main
----------------------------------------------------------*/

int main(int argc, char *argv[])
{
    int serverSocket;
    int clientSocket;

    int port = DEFAULT_SERVER_PORT;

    int opt = 1;

    struct sockaddr_in serverAddress;
    struct sockaddr_in clientAddress;

    socklen_t clientLength;

    struct sigaction sa;
    struct sigaction pipeAction;

    if (argc == 2)
    {
        if (!valid_port(argv[1]))
        {
            fprintf(stderr,
                    "Invalid port number.\n");
            return EXIT_FAILURE;
        }

        port = atoi(argv[1]);
    }
    else if (argc > 2)
    {
        fprintf(stderr,
                "Usage: ./server [port]\n");
        return EXIT_FAILURE;
    }

    memset(&sa, 0, sizeof(sa));

    sa.sa_handler = sigchld_handler;

    sigemptyset(&sa.sa_mask);

    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;

    if (sigaction(SIGCHLD,
                  &sa,
                  NULL) < 0)
    {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    memset(&pipeAction, 0, sizeof(pipeAction));

    pipeAction.sa_handler = sigpipe_handler;

    sigemptyset(&pipeAction.sa_mask);

    if (sigaction(SIGPIPE,
                  &pipeAction,
                  NULL) < 0)
    {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    serverSocket =
        socket(AF_INET,
               SOCK_STREAM,
               0);

    if (serverSocket < 0)
    {
        perror("socket");
        return EXIT_FAILURE;
    }

    printf("Socket created successfully.\n");

    if (setsockopt(serverSocket,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &opt,
                   sizeof(opt)) < 0)
    {
        perror("setsockopt");
        close(serverSocket);
        return EXIT_FAILURE;
    }

    memset(&serverAddress,
           0,
           sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(port);

        /*----------------------------------------------------------
        Bind
    ----------------------------------------------------------*/

    if (bind(serverSocket,
             (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        perror("bind");
        close(serverSocket);
        return EXIT_FAILURE;
    }

    printf("Bind successful.\n");

    /*----------------------------------------------------------
        Listen
    ----------------------------------------------------------*/

    if (listen(serverSocket, 5) < 0)
    {
        perror("listen");
        close(serverSocket);
        return EXIT_FAILURE;
    }

    printf("Server listening on port %d...\n", port);

    /*----------------------------------------------------------
        Accept Connections
    ----------------------------------------------------------*/

    while (1)
    {
        clientLength = sizeof(clientAddress);

        clientSocket =
            accept(serverSocket,
                   (struct sockaddr *)&clientAddress,
                   &clientLength);

        if (clientSocket < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("accept");
            continue;
        }

        printf("\nClient connected!\n");

        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");
            close(clientSocket);
            continue;
        }

        /*
         * Child process
         */
        if (pid == 0)
        {
            LoginRequest login;

            close(serverSocket);

            memset(&login,
                   0,
                   sizeof(login));

            /*
             * Receive the fixed-length
             * authentication request.
             */
            if (!recv_all(clientSocket,
                          &login,
                          sizeof(login)))
            {
                fprintf(stderr,
                        "Failed to receive login request.\n");

                close(clientSocket);
                _exit(EXIT_FAILURE);
            }

            /*
             * Ensure both strings are
             * always terminated.
             */
            login.username[USERNAME_SIZE - 1] = '\0';
            login.password[PASSWORD_SIZE - 1] = '\0';

            printf("Username: %s\n",
                   login.username);

            char authReply[BUFFER_SIZE];

            memset(authReply,
                   0,
                   sizeof(authReply));

            if (!authenticate(login.username,
                              login.password))
            {
                strcpy(authReply,
                       AUTH_FAILED);

                if (!send_all(clientSocket,
                              authReply,
                              BUFFER_SIZE))
                {
                    close(clientSocket);
                    _exit(EXIT_FAILURE);
                }

                printf("Authentication failed.\n");

                close(clientSocket);
                _exit(EXIT_SUCCESS);
            }

            strcpy(authReply,
                   AUTH_SUCCESS);

            if (!send_all(clientSocket,
                          authReply,
                          BUFFER_SIZE))
            {
                close(clientSocket);
                _exit(EXIT_FAILURE);
            }

            printf("Authentication successful.\n");

                        /*
             * Redirect standard input/output/error
             * to the connected client socket.
             */
            if (dup2(clientSocket, STDIN_FILENO) < 0)
            {
                perror("dup2 stdin");
                close(clientSocket);
                _exit(EXIT_FAILURE);
            }

            if (dup2(clientSocket, STDOUT_FILENO) < 0)
            {
                perror("dup2 stdout");
                close(clientSocket);
                _exit(EXIT_FAILURE);
            }

            if (dup2(clientSocket, STDERR_FILENO) < 0)
            {
                perror("dup2 stderr");
                close(clientSocket);
                _exit(EXIT_FAILURE);
            }

            close(clientSocket);

            /*
             * Launch the Part A shell.
             *
             * NOTE:
             * The shell executable and users.txt must be
             * located in the current working directory.
             */
            execl("./shell",
                  "shell",
                  NULL);

            perror("execl");

            _exit(EXIT_FAILURE);
        }

        /*
         * Parent process
         *
         * Parent keeps listening for new clients.
         */
        close(clientSocket);
    }

    if (close(serverSocket) < 0)
    {
        perror("close");
    }

    return EXIT_SUCCESS;
}