#include <stddef.h>
#include <errno.h>
#include <sys/socket.h>

#include "net_utils.h"

// R02 改善前測試版本
// 缺少完整的過長訊息處理機制

int recv_line(int fd, char *buffer, size_t size)
{
    size_t pos = 0;

    if (buffer == NULL || size < 2)
    {
        errno = EINVAL;
        return -1;
    }

    while (pos < size - 1)
    {
        char c;

        ssize_t n = recv(fd, &c, 1, 0);

        if (n == 0)
            return pos == 0 ? 0 : -1;

        if (n < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (c == '\n')
        {
            buffer[pos] = '\0';
            return 1;
        }

        if (c != '\r')
        {
            buffer[pos++] = c;
        }
    }

    // 問題：緩衝區滿了就當成完整訊息
    // 沒有繼續讀取剩餘資料
    buffer[pos] = '\0';

    return 1;
}

