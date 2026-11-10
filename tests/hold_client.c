#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "net_utils.h"

#define SERVER_IP "127.0.0.1"
#define PORT 8888
#define BUFFER_SIZE 256

int main(void)
{
    int client_fd;
    int status = 1;

    struct sockaddr_in server_addr;
    char response[BUFFER_SIZE];

    // 立即顯示輸出
    setvbuf(stdout, NULL, _IONBF, 0);

    // 建立 Socket
    client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd < 0)
    {
        perror("socket failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, SERVER_IP,
                  &server_addr.sin_addr) != 1)
    {
        fprintf(stderr, "Invalid IP\n");
        goto cleanup;
    }

    // 連接 Server
    if (connect(client_fd,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("connect failed");
        goto cleanup;
    }

    printf("[Client PID: %ld] Connected!\n",
           (long)getpid());

    // 接收 READY
    int result = recv_line(
        client_fd,
        response,
        sizeof(response)
    );

    if (result != 1 ||
        strncmp(response, "READY ", 6) != 0)
    {
        fprintf(stderr, "Invalid READY response\n");
        goto cleanup;
    }

    printf("[Client PID: %ld] %s\n",
           (long)getpid(), response);

    // 每 15 秒查詢一次系統資訊
    // 總共維持約 90 秒
    for (int i = 1; i <= 6; i++)
    {
        sleep(15);

        if (send_text(client_fd, "INFO\n") < 0)
        {
            perror("send failed");
            goto cleanup;
        }

        result = recv_line(
            client_fd,
            response,
            sizeof(response)
        );

        if (result != 1 ||
            strncmp(response, "INFO ", 5) != 0)
        {
            fprintf(stderr, "Invalid INFO response\n");
            goto cleanup;
        }

        printf("[Client PID: %ld] "
               "INFO successful (%d/6)\n",
               (long)getpid(), i);
    }

    // 正常結束
    if (send_text(client_fd, "QUIT\n") < 0)
    {
        perror("send failed");
        goto cleanup;
    }

    result = recv_line(
        client_fd,
        response,
        sizeof(response)
    );

    if (result != 1 || strcmp(response, "BYE") != 0)
    {
        fprintf(stderr, "Invalid BYE response\n");
        goto cleanup;
    }

    printf("[Client PID: %ld] "
           "Test completed successfully!\n",
           (long)getpid());

    status = 0;

cleanup:
    close(client_fd);
    return status;
}
