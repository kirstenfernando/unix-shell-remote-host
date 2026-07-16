#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <termios.h>
#include <signal.h>

#include <arpa/inet.h>
#include <netdb.h>

#include <sys/socket.h>
#include <sys/select.h>

#include "protocol.h"

/* Validate Port Number */

static int valid_port(const char *portString)
{
    char *endptr;
    long port;

    port = strtol(portString, &endptr, 10);

    if (*endptr != '\0')
    {
        return 0;
    }

    if (port < 1 || port > 65535)
    {
        return 0;
    }

    return 1;
}

/* Usage */

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s [hostname-or-ip] [port]\n",
            program);
}

/* Main */

int main(int argc, char *argv[])
{
    int clientSocket = -1;

    char hostname[256];
    char portString[16];

    struct addrinfo hints;
    struct addrinfo *result;
    struct addrinfo *rp;

    LoginRequest login;

    char authBuffer[AUTH_RESPONSE_SIZE];
    char buffer[BUFFER_SIZE];

    fd_set readfds;

    /* Process command line arguments */
    /* use localhost and assigned port by default */
    strcpy(hostname, DEFAULT_SERVER_IP);
    snprintf(portString,
             sizeof(portString),
             "%d",
             DEFAULT_SERVER_PORT);

    if (argc == 2)
    {
        strncpy(hostname,
                argv[1],
                sizeof(hostname) - 1);

        hostname[sizeof(hostname) - 1] = '\0';
    }

    else if (argc == 3)
    {
        strncpy(hostname,
                argv[1],
                sizeof(hostname) - 1);

        hostname[sizeof(hostname) - 1] = '\0';

        if (!valid_port(argv[2]))
        {
            fprintf(stderr,
                    "Invalid port number.\n");

            return EXIT_FAILURE;
        }

        strncpy(portString,
                argv[2],
                sizeof(portString) - 1);

        portString[sizeof(portString) - 1] = '\0';
    }

    else if (argc > 3)
    {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    /* Resolve hostname */

    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int addressResult;

    addressResult = getaddrinfo(hostname,
                                portString,
                                &hints,
                                &result);

    if (addressResult != 0)
    {
        fprintf(stderr,
                "Unable to resolve host: %s\n",
                gai_strerror(addressResult));

        return EXIT_FAILURE;
    }

    /* try each resolved server address */
    for (rp = result; rp != NULL; rp = rp->ai_next)
    {
        clientSocket =
            socket(rp->ai_family,
                   rp->ai_socktype,
                   rp->ai_protocol);

        if (clientSocket < 0)
        {
            continue;
        }

        if (connect(clientSocket,
                    rp->ai_addr,
                    rp->ai_addrlen) == 0)
        {
            break;
        }

        close(clientSocket);
        clientSocket = -1;
    }

    freeaddrinfo(result);

    if (clientSocket < 0)
    {
        fprintf(stderr,
                "Unable to connect to server.\n");

        return EXIT_FAILURE;
    }

    printf("Connected to server.\n");

    /* Authentication */

    memset(&login, 0, sizeof(login));

    printf("Username: ");

    if (scanf("%49s", login.username) != 1)
    {
        fprintf(stderr, "Unable to read username.\n");
        close(clientSocket);
        return EXIT_FAILURE;
    }

    printf("Password: ");

    if (scanf("%49s", login.password) != 1)
    {
        fprintf(stderr, "Unable to read password.\n");
        close(clientSocket);
        return EXIT_FAILURE;
    }

    getchar();

    if (!send_all(clientSocket,
                  &login,
                  sizeof(login)))
    {
        fprintf(stderr,
                "Failed to send login request.\n");

        close(clientSocket);
        return EXIT_FAILURE;
    }

    memset(authBuffer, 0, sizeof(authBuffer));

    if (!recv_all(clientSocket,
                  authBuffer,
                  AUTH_RESPONSE_SIZE))
    {
        fprintf(stderr,
                "Server disconnected during authentication.\n");

        close(clientSocket);
        return EXIT_FAILURE;
    }

    printf("%s\n", authBuffer);

    if (strcmp(authBuffer,
               AUTH_SUCCESS) != 0)
    {
        printf("Authentication failed.\n");

        close(clientSocket);
        return EXIT_SUCCESS;
    }

    printf("Authenticated.\n");

     /*
      * Ignore local terminal signals so the client is not terminated or suspended during the remote session.
      * These signals are not forwarded to the remote shell.
      */

    struct sigaction ignoreAction;

    sigemptyset(&ignoreAction.sa_mask);
    ignoreAction.sa_flags = SA_RESTART;
    ignoreAction.sa_handler = SIG_IGN;

    if (sigaction(SIGINT, &ignoreAction, NULL) == -1)
    {
        perror("sigaction SIGINT");
        close(clientSocket);
        return EXIT_FAILURE;
    }

    if (sigaction(SIGQUIT, &ignoreAction, NULL) == -1)
    {
        perror("sigaction SIGQUIT");
        close(clientSocket);
        return EXIT_FAILURE;
    }

    if (sigaction(SIGTSTP, &ignoreAction, NULL) == -1)
    {
        perror("sigaction SIGTSTP");
        close(clientSocket);
        return EXIT_FAILURE;
    }

    /* Interactive Remote Shell */
    struct termios oldTerm;
    struct termios newTerm;

    int terminalChanged = 0;

    if (isatty(STDIN_FILENO))
    {
        if (tcgetattr(STDIN_FILENO, &oldTerm) == -1)
        {
            perror("tcgetattr");
            close(clientSocket);
            return EXIT_FAILURE;
        }

        /* disable line buffering and local terminal echo */
        newTerm = oldTerm;
        newTerm.c_lflag &= ~(ICANON | ECHO);

        if (tcsetattr(STDIN_FILENO, TCSANOW, &newTerm) == -1)
        {
            perror("tcsetattr");
            close(clientSocket);
            return EXIT_FAILURE;
        }

        terminalChanged = 1;
    }

    while (1)
    {
        FD_ZERO(&readfds);

        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(clientSocket, &readfds);

        int maxfd;

        if (STDIN_FILENO > clientSocket)
        {
            maxfd = STDIN_FILENO;
        }

        else
        {
            maxfd = clientSocket;
        }

        if (select(maxfd + 1,
                   &readfds,
                   NULL,
                   NULL,
                   NULL) < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("select");
            break;
        }

        /* send keyboard input to remote shell */
        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            ssize_t bytesRead;

            do
            {
                bytesRead =
                    read(STDIN_FILENO,
                         buffer,
                         sizeof(buffer));
            }
            while (bytesRead < 0 && errno == EINTR);

            if (bytesRead == 0)
            {
                break;
            }

            if (bytesRead < 0)
            {
                perror("read");
                break;
            }

            if (!send_all(clientSocket,
                          buffer,
                          (size_t)bytesRead))
            {
                fprintf(stderr,
                        "Unable to send input to server.\n");
                break;
            }
        }

        /* display output received from remote shell */
        if (FD_ISSET(clientSocket, &readfds))
        {
            ssize_t bytesReceived;

            do
            {
                bytesReceived =
                recv(clientSocket, buffer, sizeof(buffer), 0);
            }

            while (bytesReceived < 0 && errno == EINTR);

            if (bytesReceived < 0)
            {
                perror("recv");
                break;
            }

            if (bytesReceived == 0)
            {
                break;
            }

            ssize_t totalWritten = 0;

            while (totalWritten < bytesReceived)
            {
                ssize_t bytesWritten =
                    write(STDOUT_FILENO,
                          buffer + totalWritten,
                          (size_t)(bytesReceived -
                               totalWritten));

                if (bytesWritten < 0)
                {
                    if (errno == EINTR)
                    {
                        continue;
                    }

                    perror("write");
                    totalWritten = -1;
                    break;
                }

                totalWritten += bytesWritten;
            }

            if (totalWritten < 0)
            {
                break;
            }
        }
    }

    /* Cleanup */
    /* restore the original terminal settings */
    if (terminalChanged)
    {
        if (tcsetattr(STDIN_FILENO,
                      TCSANOW,
                      &oldTerm) == -1)
        {
            perror("tcsetattr restore");
        }
    }

    if (close(clientSocket) < 0)
    {
        perror("close");
    }

    return EXIT_SUCCESS;
}
