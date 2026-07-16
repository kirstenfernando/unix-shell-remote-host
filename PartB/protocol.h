#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>

/* default network settings */
#define DEFAULT_SERVER_IP "127.0.0.1"
#define DEFAULT_SERVER_PORT 34582

/*
 * Authentication request: exactly 100 bytes.
 *
 * Bytes 0-49:
 * Username, null terminated if shorter and padded with zero bytes.
 *
 * Bytes 50-99:
 * Password, null terminated if shorter and padded with zero bytes.
 */
#define USERNAME_SIZE 50
#define PASSWORD_SIZE 50
#define LOGIN_REQUEST_SIZE (USERNAME_SIZE + PASSWORD_SIZE)

/*
 * Authentication response: exactly 8 bytes.
 * Contains "SUCCESS" or "FAILED" with remaining bytes padded by '\0'.
 */
#define AUTH_RESPONSE_SIZE 8
#define AUTH_SUCCESS "SUCCESS"
#define AUTH_FAILED "FAILED"

/* communication buffer */
#define BUFFER_SIZE 1024

/* login request */
typedef struct
{
    char username[USERNAME_SIZE];
    char password[PASSWORD_SIZE];
} LoginRequest;

/* reliable TCP transfer functions */
int send_all(int socket,
             const void *buffer,
             size_t length);

int recv_all(int socket,
             void *buffer,
             size_t length);

#endif
