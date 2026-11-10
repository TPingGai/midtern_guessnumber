# Linux Multi-Process Client–Server Application

## 1. Project Overview

本專案使用 C 語言實作 TCP Client–Server 應用程式，並在 Ubuntu Linux 環境中執行。

Server 使用 `fork()` 為每個 Client 建立獨立子行程，不使用 Threads。

系統提供猜數字遊戲與伺服器系統資訊查詢功能，並支援動態共享函式庫、Debug Log 控制及異常處理機制。

## 2. Development Environment

開發與測試環境：

- Operating System：Ubuntu 22.04.5 LTS
- Programming Language：C
- Compiler：GCC
- Build Tool：GNU Make
- Network Protocol：TCP
- Server IP：127.0.0.1
- Server Port：8888
- Packet Capture Tool：tcpdump

Client 和 Server 在同一個 Linux 環境中透過 Loopback 介面進行通訊。

## 3. System Architecture

Server 使用以下流程處理連線：

```text
                  TCP Server
                      |
                   socket()
                      |
                    bind()
                      |
                   listen()
                      |
                   accept()
                      |
                    fork()
                      |
             +--------+--------+
             |                 |
        Parent Process    Child Process
             |                 |
        Accept Clients    Handle Client
                               |
                       Guess Number Game
                       System Information
                               |
                         Close Connection
```

每個 Client 由獨立的子行程處理，因此不同 Client 的遊戲答案與狀態互不影響。

## 4. Project Structure

```text
socket_submission/
│
├── Makefile
├── README.md
│
├── server/
│   └── server.c
│
├── client/
│   └── client.c
│
├── common/
│   ├── game.c
│   ├── game.h
│   ├── net_utils.c
│   ├── net_utils.h
│   └── libcommon.so
│
├── tests/
│   ├── hold_client.c
│   ├── test_game.c
│   ├── test_r03_disconnect.c
│   ├── server_r02_before.c
│   └── recv_line_before.c
│
├── archive/
│
├── captures/
│   └── tcp_game.pcap
│
└── evidence/
```

其中 `libcommon.so` 由 Makefile 編譯產生。

## 5. Build Instructions

進入專案資料夾：

```bash
cd ~/socket_submission
```

編譯正式版本：

```bash
make clean
make DEBUG=0
```

編譯包含 Debug 功能的版本：

```bash
make clean
make DEBUG=1
```

編譯測試程式：

```bash
make test-build
```

清除編譯產物：

```bash
make clean
```

修改 Debug 編譯設定時，應先執行 `make clean`，確保程式使用新的編譯參數。

## 6. Run Server and Client

開啟第一個 Terminal，執行：

```bash
./server/server
```

開啟第二個 Terminal，執行：

```bash
./client/client
```

Client 連線成功後，即可進行猜數字遊戲。

### Available Commands

`1234`

輸入四位不重複數字，向 Server 發送猜測。

`INFO`

查詢 Server 作業系統、Linux Kernel、CPU 數量、記憶體容量及 Uptime。

`QUIT`

結束遊戲並關閉連線。

目前指令需要使用大寫英文。

## 7. Dynamic Shared Library

Client 與 Server 共同使用：

```text
common/libcommon.so
```

共享函式包括：

`send_text()`

負責完整傳送文字資料。

`recv_line()`

負責接收以換行字元結尾的完整訊息。

可透過以下指令檢查動態函式庫連結：

```bash
ldd server/server
ldd client/client
```

兩個程式都應顯示 `libcommon.so` 的正確載入路徑。

## 8. Debug Log Control

本專案提供兩層 Debug 控制。

### Compile-time Debug

啟用：

```bash
make clean
make DEBUG=1
```

關閉：

```bash
make clean
make DEBUG=0
```

### Runtime Debug

一般執行：

```bash
./server/server
```

啟用執行時 Debug：

```bash
./server/server --debug
```

只有編譯時啟用 Debug，且執行時指定 `--debug`，才會顯示 Debug 訊息。

Debug 模式可用來查看子行程及遊戲答案等開發資訊。

## 9. Robustness Mechanisms

### R01：Connection Timeout

正式版本設定 60 秒接收逾時。

當 Client 長時間沒有傳送資料時，Server 會結束該連線的處理程序，避免子行程無限等待。

R01 原始測試使用 10 秒逾時，比較 15 秒閒置前後的連線狀態。

相關原始碼保留於 `archive/`。

### R02：Oversized Message Handling

Server 透過 `recv_line()` 檢查接收資料長度。

當訊息超過緩衝區容量時，Server 會拒絕該筆訊息，並回傳：

```text
INVALID Message too long.
```

改善前測試版本：

```bash
./tests/server_r02_before
```

此版本使用 Port 8889。

改善前版本可能將一筆過長訊息錯誤拆分成多筆訊息。

正式版本會完整處理過長訊息，避免影響後續指令。

### R03：Abnormal Disconnection

系統透過 `MSG_NOSIGNAL` 等機制處理 Socket 傳送失敗，避免傳送操作因 `SIGPIPE` 造成行程異常終止。

改善前測試：

```bash
./tests/test_r03_disconnect before
echo $?
```

改善後測試：

```bash
./tests/test_r03_disconnect after
echo $?
```

R03 控制實驗使用 Unix Domain Socket 模擬對方突然斷線，另外也曾使用 TCP RST 驗證正式 Server 的異常斷線處理。

## 10. Additional Testing

猜數字邏輯測試：

```bash
./tests/test_game
```

測試內容包含數字格式驗證、幾 A 幾 B 計算及隨機答案格式驗證。

專案另外提供 `hold_client.c`，用於多 Client 連線測試。

Server 使用 `fork()` 建立子行程，可透過 `ps` 與 `ss` 檢查同時存在的連線及行程。

## 11. Packet Capture

本專案使用 tcpdump 擷取 Loopback 流量。

擷取指令：

```bash
sudo tcpdump -i lo -nn -s 0 -w captures/tcp_game.pcap 'tcp port 8888'
```

讀取封包：

```bash
sudo tcpdump -nn -r captures/tcp_game.pcap
```

查看 ASCII 傳輸內容：

```bash
sudo tcpdump -nn -A -r captures/tcp_game.pcap
```

封包分析內容包含：

TCP Three-way Handshake、Client–Server 資料傳輸，以及 TCP 正常關閉連線的 FIN 與 ACK 封包。

## 12. Notes

本專案使用 TCP 明文傳輸，沒有提供 TLS 加密。

正式 Server 預設監聽 `127.0.0.1:8888`，僅供本機測試。

測試程式、封包擷取檔與相關原始碼已包含在專案資料夾內。
