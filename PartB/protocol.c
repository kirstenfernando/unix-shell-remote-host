#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>

#include "protocol.h"

/*
 *----------------------------------------------------------
 * send_all()
 *
 * Sends exactly "length" bytes unless an error occurs.
 * Returns:
 *      1 = Success
 *      0 = Failure
 *----------------------------------------------------------
 */

int send_all(int socket,
             const void *buffer,
             size_t length)
{
    const char *ptr = (const char *)buffer;
    size_t totalSent = 0;

    while (totalSent < length)
    {
        ssize_t bytesSent =
            send(socket,
                 ptr + totalSent,
                 length - totalSent,
#ifdef MSG_NOSIGNAL
                 MSG_NOSIGNAL
#else
                 0
#endif
            );

        if (bytesSent < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return 0;
        }

        if (bytesSent == 0)
        {
            return 0;
        }

        totalSent += bytesSent;
    }

    return 1;
}

/*
 *----------------------------------------------------------
 * recv_all()
 *
 * Receives exactly "length" bytes unless the connection
 * closes or an error occurs.
 *
 * Returns:
 *      1 = Success
 *      0 = Failure
 *----------------------------------------------------------
 */

int recv_all(int socket,
             void *buffer,
             size_t length)
{
    char *ptr = (char *)buffer;
    size_t totalReceived = 0;

    while (totalReceived < length)
    {
        ssize_t bytesReceived =
            recv(socket,
                 ptr + totalReceived,
                 length - totalReceived,
                 0);

        if (bytesReceived < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return 0;
        }

        /*
         * Peer closed connection before the
         * complete message was received.
         */
        if (bytesReceived == 0)
        {
            return 0;
        }

        totalReceived += bytesReceived;
    }

    return 1;
}