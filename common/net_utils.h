#ifndef NET_UTILS_H
#define NET_UTILS_H

#include <stddef.h>

// 傳送完整文字
int send_text(int fd, const char *message);

// 接收完整的一行訊息
// 1 = 成功
// 0 = 對方關閉連線
// -1 = 接收錯誤
// -2 = 訊息過長
int recv_line(int fd, char *buffer, size_t size);

#endif
