#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>

/* Default network configuration */
/* Replace XXXXX with your assigned Murdoch port */
#define SERVER_PORT 5000

/* Buffer sizes */
#define USERNAME_SIZE 50
#define PASSWORD_SIZE 50

/* Authentication request:
   50 bytes username + 50 bytes password = exactly 100 bytes */
#define LOGIN_REQUEST_SIZE (USERNAME_SIZE + PASSWORD_SIZE)

#define OUTPUT_SIZE 4096
#define BUFFER_SIZE 1024

/* Authentication responses */
#define AUTH_SUCCESS "SUCCESS"
#define AUTH_FAILED  "FAILED"

/* Fixed-length authentication structure */
typedef struct
{
    char username[USERNAME_SIZE];
    char password[PASSWORD_SIZE];
} LoginRequest;

/* Reliable send/receive helpers */
int send_all(int socket, const void *buffer, size_t length);
int recv_all(int socket, void *buffer, size_t length);

#endif