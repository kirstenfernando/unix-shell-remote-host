#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>

/*----------------------------------------------------------
    Default Network Configuration
----------------------------------------------------------*/

/*
 * Default localhost server.
 * The client may override both hostname and port
 * using command-line arguments.
 */
#define DEFAULT_SERVER_IP "127.0.0.1"


#define DEFAULT_SERVER_PORT 334582


/*----------------------------------------------------------
    Authentication Protocol
----------------------------------------------------------*/

/*
 * Authentication Request
 *
 * Exactly 100 bytes
 *
 * Bytes 0-49
 * Username
 * - null terminated if shorter
 * - padded with zero bytes
 *
 * Bytes 50-99
 * Password
 * - null terminated if shorter
 * - padded with zero bytes
 */

#define USERNAME_SIZE 50
#define PASSWORD_SIZE 50

#define LOGIN_REQUEST_SIZE (USERNAME_SIZE + PASSWORD_SIZE)

/*
 * Authentication Response
 *
 * Exactly 8 bytes.
 *
 * "SUCCESS"
 * or
 * "FAILED"
 *
 * Remaining bytes are padded with '\0'.
 */

#define AUTH_RESPONSE_SIZE 8

#define AUTH_SUCCESS "SUCCESS"
#define AUTH_FAILED  "FAILED"


/*----------------------------------------------------------
    Communication Buffers
----------------------------------------------------------*/

#define BUFFER_SIZE 1024
#define OUTPUT_SIZE 4096


/*----------------------------------------------------------
    Login Structure
----------------------------------------------------------*/

typedef struct
{
    char username[USERNAME_SIZE];
    char password[PASSWORD_SIZE];

} LoginRequest;


/*----------------------------------------------------------
    Reliable TCP Helpers
----------------------------------------------------------*/

int send_all(int socket,
             const void *buffer,
             size_t length);

int recv_all(int socket,
             void *buffer,
             size_t length);

#endif