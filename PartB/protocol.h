#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>

/* Default network configuration */
#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 5000

/* Authentication buffer sizes */
#define USERNAME_SIZE 50
#define PASSWORD_SIZE 50

/* Authentication request:
   50-byte username + 50-byte password = exactly 100 bytes */
#define LOGIN_REQUEST_SIZE (USERNAME_SIZE + PASSWORD_SIZE)

/* Communication buffer sizes */
#define BUFFER_SIZE 1024          /* Maximum size of a single network transfer */
#define OUTPUT_SIZE 4096          /* Maximum size of command output */

/* Authentication responses */
#define AUTH_SUCCESS "SUCCESS"
#define AUTH_FAILED  "FAILED"

/* Login request structure */
typedef struct
{
    char username[USERNAME_SIZE];
    char password[PASSWORD_SIZE];
} LoginRequest;

/* Reliable send/receive helpers */
int send_all(int socket, const void *buffer, size_t length);
int recv_all(int socket, void *buffer, size_t length);

#endif