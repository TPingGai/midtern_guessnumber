#include <errno.h>
#include <string.h>
#include <sys/socket.h>

#include "net_utils.h"

// 確保訊息完整傳送
int send_text(int fd, const char *message)
{
    if (message == NULL)
    {
        errno = EINVAL;
        return -1;
    }

    size_t length = strlen(message);
    size_t sent = 0;

    while (sent < length)
    {
        ssize_t n = send(
            fd,
            message + sent,
            length - sent,
            MSG_NOSIGNAL
        );

        if (n < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (n == 0)
        {
            errno = EPIPE;
            return -1;
        }

        sent += (size_t)n;
    }

    return 0;
}


// 接收一行完整訊息
int recv_line(int fd, char *buffer, size_t size)
{
    size_t pos = 0;
    int too_long = 0;

    if (buffer == NULL || size == 0)
    {
        errno = EINVAL;
        return -1;
    }

    while (1)
    {
        char c;

        ssize_t n = recv(fd, &c, 1, 0);

        if (n == 0)
        {
            if (pos == 0)
                return 0;

            return -1;
        }

        if (n < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (c == '\n')
        {
            buffer[pos] = '\0';

            if (too_long)
                return -2;

            return 1;
        }

        if (c == '\r')
            continue;

        if (pos < size - 1)
        {
            buffer[pos++] = c;
        }
        else
        {
            too_long = 1;
        }
    }
}
