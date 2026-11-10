#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>

#include "net_utils.h"

int main(int argc, char *argv[])
{
    int fd[2];

    if (argc != 2 ||
        (strcmp(argv[1], "before") != 0 &&
         strcmp(argv[1], "after") != 0))
    {
        printf("Usage: %s before|after\n", argv[0]);
        return 1;
    }

    // 建立一組已連線的本機 Socket
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd) < 0)
    {
        perror("socketpair failed");
        return 1;
    }

    // 模擬對方突然中斷連線
    close(fd[1]);

    // 使用 SIGPIPE 預設處理方式
    signal(SIGPIPE, SIG_DFL);

    if (strcmp(argv[1], "before") == 0)
    {
        printf("=== R03 BEFORE ===\n");
        printf("Sending to disconnected socket...\n");
        fflush(stdout);

        // 改善前：直接使用 send()
        ssize_t n = send(fd[0], "PING\n", 5, 0);

        printf("send result: %zd\n", n);
    }
    else
    {
        printf("=== R03 AFTER ===\n");
        printf("Sending to disconnected socket...\n");

        // 改善後：使用共享函式庫
        if (send_text(fd[0], "PING\n") < 0)
        {
            printf("Send failed safely: %s\n",
                   strerror(errno));
        }

        printf("Program continues normally.\n");
    }

    close(fd[0]);

    return 0;
}
