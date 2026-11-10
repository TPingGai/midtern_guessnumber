#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "net_utils.h"


#define SERVER_IP "127.0.0.1"
#define PORT 8888
#define BUFFER_SIZE 256



int main(void)
{
    int client_fd;
    struct sockaddr_in server_addr;

    char input[BUFFER_SIZE];
    char response[BUFFER_SIZE];
    char message[BUFFER_SIZE + 2];

    // 避免連線中斷時程式被 SIGPIPE 終止
    signal(SIGPIPE, SIG_IGN);

    printf("========== Guess Number Game ==========\n\n");

    // 1. 建立 Socket
    client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd < 0)
    {
        perror("socket failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(
            AF_INET,
            SERVER_IP,
            &server_addr.sin_addr) != 1)
    {
        fprintf(stderr, "Invalid Server IP\n");
        close(client_fd);
        return 1;
    }

    // 2. 連接 Server
    printf("Connecting to Server...\n");

    if (connect(
            client_fd,
            (struct sockaddr *)&server_addr,
            sizeof(server_addr)) < 0)
    {
        perror("Connection failed");
        close(client_fd);
        return 1;
    }

    printf("Connected to Server!\n\n");

    // 3. 接收 Server 的 READY 訊息
    int result = recv_line(
        client_fd,
        response,
        sizeof(response)
    );

    if (result != 1)
    {
        fprintf(stderr, "Failed to receive READY message.\n");
        close(client_fd);
        return 1;
    }

    printf("Server: %s\n\n", response);

    if (strncmp(response, "READY ", 6) != 0)
    {
        fprintf(stderr, "Unexpected Server response.\n");
        close(client_fd);
        return 1;
    }

    // 4. 玩家持續猜數字
    while (1)
    {
        printf("Enter your guess (or QUIT): ");
        fflush(stdout);

        // 讀取玩家輸入
        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            printf("\nInput ended.\n");
            break;
        }

        size_t length = strlen(input);

        // 移除換行字元
        if (length > 0 && input[length - 1] == '\n')
        {
            input[length - 1] = '\0';
        }
        else if (!feof(stdin))
        {
            // 輸入太長時，清除剩下的字元
            int ch;

            while ((ch = getchar()) != '\n' && ch != EOF)
            {
            }

            printf("Input too long. Please try again.\n");
            continue;
        }

        // 加入通訊協定要求的換行字元
        snprintf(
            message,
            sizeof(message),
            "%s\n",
            input
        );

        // 5. 傳送猜測給 Server
        if (send_text(client_fd, message) < 0)
        {
            perror("send failed");
            break;
        }

        // 6. 接收 Server 的判斷結果
        result = recv_line(
            client_fd,
            response,
            sizeof(response)
        );

        if (result != 1)
        {
            if (result == 0)
                printf("Server disconnected.\n");
            else
                printf("Failed to receive Server response.\n");

            break;
        }

        printf("Server: %s\n\n", response);

        // 7. 猜中答案
        if (strncmp(response, "WIN ", 4) == 0)
        {
            printf("Congratulations! You win!\n");
            break;
        }

        // 8. 玩家離開
        if (strcmp(response, "BYE") == 0)
        {
            printf("Goodbye!\n");
            break;
        }
    }

    // 9. 關閉連線
    close(client_fd);

    printf("Client closed.\n");

    return 0;
}
