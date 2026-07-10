#ifndef PROTOCOL_H
#define PROTOCOL_H

/* Network configuration */
#define SERVER_PORT 5000
#define SERVER_IP "127.0.0.1"

/* Buffer sizes */
#define BUFFER_SIZE 1024
#define USERNAME_SIZE 50
#define PASSWORD_SIZE 50
#define COMMAND_SIZE 256
#define OUTPUT_SIZE 4096

/* Authentication messages */
#define AUTH_SUCCESS "SUCCESS"
#define AUTH_FAILED  "FAILED"

/* Login request structure */
typedef struct
{
    char username[USERNAME_SIZE];
    char password[PASSWORD_SIZE];
} LoginRequest;

#endif