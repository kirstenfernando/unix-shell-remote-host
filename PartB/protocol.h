#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>

/*----------------------------------------------------------
    Default Network Configuration
----------------------------------------------------------*/

/* Default server used for localhost testing */
#define DEFAULT_SERVER_IP    "127.0.0.1"

/*
 * Replace XXXXX with the first five digits of your
 * Murdoch student ID.
 */
#define DEFAULT_SERVER_PORT  5000


/*----------------------------------------------------------
    Authentication Message Format
----------------------------------------------------------*/

/*
 * Authentication Request
 *
 * Total Size : 100 bytes
 *
 * Bytes 0 - 49
 * Username
 *
 * Bytes 50 - 99
 * Password
 */

#define USERNAME_SIZE        50
#define PASSWORD_SIZE        50

#define LOGIN_REQUEST_SIZE \
        (USERNAME_SIZE + PASSWORD_SIZE)


/*----------------------------------------------------------
    Communication Buffers
----------------------------------------------------------*/

/* Fixed network transfer size */
#define BUFFER_SIZE          1024

/* Maximum shell output buffer */
#define OUTPUT_SIZE          4096


/*----------------------------------------------------------
    Authentication Responses
----------------------------------------------------------*/

/*
 * Fixed-length authentication messages.
 * These are always transmitted using BUFFER_SIZE bytes
 * to keep the protocol consistent.
 */
#define AUTH_SUCCESS "SUCCESS"
#define AUTH_FAILED  "FAILED"


/*----------------------------------------------------------
    Login Structure
----------------------------------------------------------*/

typedef struct
{
    char username[USERNAME_SIZE];
    char password[PASSWORD_SIZE];

} LoginRequest;


/*----------------------------------------------------------
    Reliable TCP Helper Functions
----------------------------------------------------------*/

/*
 * Sends exactly length bytes.
 *
 * Returns:
 *      1  Success
 *      0  Failure / connection closed
 */
int send_all(int socket,
             const void *buffer,
             size_t length);


/*
 * Receives exactly length bytes.
 *
 * Returns:
 *      1  Success
 *      0  Failure / connection closed
 */
int recv_all(int socket,
             void *buffer,
             size_t length);

#endif