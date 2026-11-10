#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <arpa/inet.h>
#include <time.h>
#include "game.h"
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#include "net_utils.h"
#include <sys/time.h>

#define PORT 8888
#define BUFFER_SIZE 1024

// Runtime Debug control
#ifdef ENABLE_DEBUG
static int runtime_debug = 0;
#endif

// Debug Log macro
#ifdef ENABLE_DEBUG

#define DEBUG_LOG(...) do {             \
    if (runtime_debug) {                \
        fprintf(stderr, "[DEBUG] ");    \
        fprintf(stderr, __VA_ARGS__);   \
        fprintf(stderr, "\n");          \
    }                                   \
} while (0)

#else

#define DEBUG_LOG(...) ((void)0)

#endif

// 回收已經結束的子行程
void reap_children(int sig)
{
    (void)sig;

    int saved_errno = errno;

    while (waitpid(-1, NULL, WNOHANG) > 0)
    {
    }

    errno = saved_errno;
}





// 子行程負責處理 Client
void handle_client(int client_fd)
{

    // R01: Connection Timeout
    struct timeval timeout;

    timeout.tv_sec = 100;
    timeout.tv_usec = 0;

    if (setsockopt(
            client_fd,
            SOL_SOCKET,
            SO_RCVTIMEO,
            &timeout,
            sizeof(timeout)) < 0)
    {
        perror("setsockopt timeout failed");
        close(client_fd);
        return;
    }
    char buffer[64];
    char answer[5];
    char response[256];

    // 為子行程設定隨機種子
    unsigned int seed =
        (unsigned int)time(NULL) ^
        (unsigned int)getpid();

    srand(seed);

    // 產生遊戲答案
    game_generate_number(answer);

    DEBUG_LOG("Child PID: %ld, Game answer: %s",
             (long)getpid(), answer);

    printf("[Child PID: %ld] Game started.\n",
           (long)getpid());

    // 通知 Client 遊戲開始
    if (send_text(
            client_fd,
            "READY Guess 4 unique digits.\n") < 0)
    {
        perror("send failed");
        close(client_fd);
        return;
    }

    // 持續接收玩家猜測
    while (1)
    {
        int result = recv_line(
            client_fd,
            buffer,
            sizeof(buffer)
        );

        // Client 正常斷線
        if (result == 0)
        {
            printf("[Child PID: %ld] Client disconnected.\n",
                   (long)getpid());
            break;
        }

        // 接收發生錯誤
        if (result == -1)
	{
	    if (errno == EAGAIN || errno == EWOULDBLOCK)
	    {
	        printf("[Child PID: %ld] "
	               "Client idle timeout (10s).\n",
	               (long)getpid());
	    }
	    else
	    {
	        perror("recv_line failed");
	    }

	    break;
        }

        // 訊息過長
        if (result == -2)
        {
            if (send_text(client_fd,
                          "INVALID Message too long.\n") < 0)
                break;

            continue;
        }

        printf("[Child PID: %ld] Guess: %s\n",
               (long)getpid(), buffer);

        // 玩家選擇離開
        if (strcmp(buffer, "QUIT") == 0)
        {
            send_text(client_fd, "BYE\n");
            break;
        }
	// Client 查詢 Server 系統資訊
	if (strcmp(buffer, "INFO") == 0)
	{
	    struct utsname os;
	    struct sysinfo si;

	    if (uname(&os) == -1 || sysinfo(&si) == -1)
	    {
	        if (send_text(client_fd,
	                      "ERROR Cannot get system info.\n") < 0)
	            break;

	        continue;
	    }

	    // 取得線上 CPU 數量
	    long cpus = sysconf(_SC_NPROCESSORS_ONLN);

	    // 計算實體記憶體容量（MB）
	    unsigned long long ram_mb =
	        (unsigned long long)si.totalram *
	        si.mem_unit / (1024ULL * 1024ULL);

	    snprintf(
	        response,
	        sizeof(response),
	        "INFO OS=%s Kernel=%s CPU=%ld RAM=%lluMB Uptime=%lds\n",
	        os.sysname,
	        os.release,
	        cpus,
	        ram_mb,
	        (long)si.uptime
	    );

	    if (send_text(client_fd, response) < 0)
	    {
	        perror("send failed");
	        break;
	    }

	    continue;
	}
        // 檢查輸入是否合法
        if (!game_is_valid_number(buffer))
        {
            if (send_text(
                    client_fd,
                    "INVALID Enter 4 unique digits.\n") < 0)
                break;

            continue;
        }

        // 計算幾 A 幾 B
        int score = game_check_guess(buffer, answer);

        int a = score / 10;
        int b = score % 10;

        printf("[Child PID: %ld] Result: %dA%dB\n",
               (long)getpid(), a, b);

        // 玩家猜中
        if (a == 4)
        {
            if (send_text(client_fd, "WIN 4A0B\n") < 0)
                perror("send failed");

            printf("[Child PID: %ld] Player wins!\n",
                   (long)getpid());

            break;
        }

        // 回傳猜測結果
        snprintf(
            response,
            sizeof(response),
            "RESULT %dA%dB\n",
            a,
            b
        );

        if (send_text(client_fd, response) < 0)
        {
            perror("send failed");
            break;
        }
    }

    close(client_fd);

    printf("[Child PID: %ld] Game ended.\n",
           (long)getpid());
}

int main(int argc, char *argv[])
{
    // Runtime Debug setting
    if (argc == 2 && strcmp(argv[1], "--debug") == 0)
    {
#ifdef ENABLE_DEBUG
        runtime_debug = 1;
#endif
    }
    else if (argc != 1)
    {
        fprintf(stderr,
                "Usage: %s [--debug]\n",
                argv[0]);
        return 1;
    }
    int server_fd;
    int client_fd;

    struct sockaddr_in server_addr;

    // 讓父行程和子行程的輸出立即顯示
    setvbuf(stdout, NULL, _IONBF, 0);

    // 設定子行程結束時的處理方式
    struct sigaction sa = {0};

    sa.sa_handler = reap_children;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;

    if (sigaction(SIGCHLD, &sa, NULL) < 0)
    {
        perror("sigaction failed");
        return 1;
    }

    // 避免傳送資料到已斷線的 Client 時，
    // 因 SIGPIPE 直接終止行程
    signal(SIGPIPE, SIG_IGN);

    // 1. 建立 TCP Socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("socket failed");
        return 1;
    }

    // 2. 設定 Server IP 和 Port
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    server_addr.sin_port = htons(PORT);

    int opt = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt failed");
        close(server_fd);
        return 1;
    }

    // 3. 綁定 IP 和 Port
    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("bind failed");
        close(server_fd);
        return 1;
    }

    // 4. 開始監聽
    if (listen(server_fd, 10) < 0)
    {
        perror("listen failed");
        close(server_fd);
        return 1;
    }

    printf("Server started on 127.0.0.1:%d\n", PORT);
    printf("Parent PID: %ld\n", (long)getpid());
    printf("Waiting for client connections...\n");

    // 5. 持續接受 Client 連線
    while (1)
    {
        client_fd = accept(server_fd, NULL, NULL);

        if (client_fd < 0)
        {
            if (errno == EINTR)
                continue;

            perror("accept failed");
            continue;
        }

        printf("New client connected!\n");

        // 6. 建立子行程
        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork failed");
            close(client_fd);
            continue;
        }

        if (pid == 0)
        {
            // 子行程

            // 子行程不需要監聽 Socket
            close(server_fd);

            handle_client(client_fd);

            _exit(0);
        }
        else
        {
            // 父行程

            printf("[Parent] Created child PID: %ld\n",
                   (long)pid);

            // 父行程不負責處理這個 Client
            close(client_fd);
        }
    }

    close(server_fd);

    return 0;
}
