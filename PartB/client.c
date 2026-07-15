#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <ctype.h>

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/select.h>

#include "protocol.h"

/*----------------------------------------------------------
    Validate Port Number
----------------------------------------------------------*/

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

/*----------------------------------------------------------
    Print Usage
----------------------------------------------------------*/

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s [hostname-or-ip] [port]\n",
            program);
}

/*----------------------------------------------------------
    Main
----------------------------------------------------------*/

int main(int argc, char *argv[])
{
    int clientSocket;
    int bytesReceived;

    char hostname[256];
    char portString[16];

    struct addrinfo hints;
    struct addrinfo *result;
    struct addrinfo *rp;

    LoginRequest login;

    char authBuffer[BUFFER_SIZE];
    char buffer[BUFFER_SIZE];

    fd_set readfds;

    /*--------------------------------------------
        Process Command-Line Arguments
    --------------------------------------------*/

    strcpy(hostname, DEFAULT_SERVER_IP);
    sprintf(portString, "%d", DEFAULT_SERVER_PORT);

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

    /*--------------------------------------------
        Resolve Hostname
    --------------------------------------------*/

    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(hostname,
                    portString,
                    &hints,
                    &result) != 0)
    {
        fprintf(stderr,
                "Unable to resolve host: %s\n",
                hostname);

        return EXIT_FAILURE;
    }

    clientSocket = -1;

    for (rp = result;
         rp != NULL;
         rp = rp->ai_next)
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

        /*--------------------------------------------
        Authentication
    --------------------------------------------*/

    memset(&login, 0, sizeof(login));

    printf("Username: ");
    scanf("%49s", login.username);

    printf("Password: ");
    scanf("%49s", login.password);

    getchar();      /* Remove newline */

    /*
     * Send fixed-length authentication request
     * (exactly 100 bytes)
     */
    if (!send_all(clientSocket,
                  &login,
                  sizeof(login)))
    {
        fprintf(stderr,
                "Failed to send login request.\n");

        close(clientSocket);
        return EXIT_FAILURE;
    }

    /*
     * Receive fixed-length authentication response.
     * The server sends BUFFER_SIZE bytes.
     */
    memset(authBuffer, 0, sizeof(authBuffer));

    if (!recv_all(clientSocket,
                  authBuffer,
                  BUFFER_SIZE))
    {
        fprintf(stderr,
                "Server disconnected during authentication.\n");

        close(clientSocket);
        return EXIT_FAILURE;
    }

    printf("%s\n", authBuffer);

    if (strcmp(authBuffer, AUTH_SUCCESS) != 0)
    {
        printf("Authentication failed.\n");

        close(clientSocket);
        return EXIT_SUCCESS;
    }

    printf("Authenticated.\n");

    /*--------------------------------------------
        Interactive Remote Shell
    --------------------------------------------*/

    while (1)
    {
        FD_ZERO(&readfds);

        FD_SET(STDIN_FILENO,
               &readfds);

        FD_SET(clientSocket,
               &readfds);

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
            if (errno == EINTR)
            {
                continue;
            }

            perror("select");
            break;
        }

        /*
         * Keyboard input
         */
        if (FD_ISSET(STDIN_FILENO,
                     &readfds))
        {
            memset(buffer,
                   0,
                   sizeof(buffer));

            if (fgets(buffer,
                      sizeof(buffer),
                      stdin) == NULL)
            {
                printf("\nInput closed.\n");
                break;
            }

            if (send(clientSocket,
                     buffer,
                     strlen(buffer),
                     0) < 0)
            {
                perror("send");
                break;
            }

                    }

        /*
         * Output received from server
         */
        if (FD_ISSET(clientSocket,
                     &readfds))
        {
            memset(buffer,
                   0,
                   sizeof(buffer));

            bytesReceived =
                recv(clientSocket,
                     buffer,
                     sizeof(buffer) - 1,
                     0);

            if (bytesReceived < 0)
            {
                if (errno == EINTR)
                {
                    continue;
                }

                perror("recv");
                break;
            }

            if (bytesReceived == 0)
            {
                printf("\nServer disconnected.\n");
                break;
            }

            buffer[bytesReceived] = '\0';

            printf("%s", buffer);
            fflush(stdout);
        }
    }

    /*
     * Cleanup
     */
    if (close(clientSocket) < 0)
    {
        perror("close");
    }

    return EXIT_SUCCESS;
}