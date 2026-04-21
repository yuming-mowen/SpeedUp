// client.cpp
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <thread>
#include <string>
#include <atomic>
#include <cmath>
#include <Windows.h>
#include <algorithm> 
#include <random>    
#include <chrono>
#include <omp.h>
#include "SIMD_mul.h"

// 最大线程数（与服务器保持一致）
#define MAX_THREADS 64
// 每个线程处理的数据量
#define SUBDATANUM 1000000
// 总数据量
#define DATANUM (SUBDATANUM * MAX_THREADS)
// 链接 Winsock 库
#pragma comment(lib, "ws2_32.lib")
// 保存计算得到的最大值
float max_val = 0.0f;

// 使用 1 字节对齐，确保网络传输结构体一致
#pragma pack(push, 1)

// 客户端发送给服务器的数据包
struct ResultPacket
{
    float  max_val;       // 客户端计算得到的 maxSpeedUP
    double elapsed_ms;    // 客户端计算耗时（毫秒）
};

#pragma pack(pop)

static double freqInvMs = []{
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return 1000.0 / f.QuadPart;
}();

// 接收线程
void recvThread(SOCKET sock)
{
    // 设置 OpenMP 线程数（仅对本线程内的并行区域生效）
    omp_set_num_threads(8); 
    
    char buf[1024];
    while (true)
    {
        // 从服务器接收数据
        int ret = recv(sock, buf, sizeof(buf) - 1, 0);
        if (ret <= 0) break;

        // 添加字符串结束符
        buf[ret] = '\0';

        // 输出服务器消息
        std::cout << "[Server] " << buf << std::endl;
    }
}

// 发送线程
void sendThread(SOCKET sock, float* data, int len)
{
    LARGE_INTEGER start, end;

    // 开始计时
    QueryPerformanceCounter(&start);

    // 执行 SIMD / OpenMP 加速计算
    max_val = maxSpeedUP(data, len);

    // 结束计时
    QueryPerformanceCounter(&end);

    // 计算耗时（毫秒）
    double elapsed_ms = (end.QuadPart - start.QuadPart) * freqInvMs;

    // 输出本地计算结果
    std::cout << "[Compute] maxSpeedUP result = " << max_val << std::endl;
    std::cout << "[Compute] elapsed time = " << elapsed_ms << " ms\n";

    // 构造发送给服务器的数据包
    ResultPacket pkt;
    pkt.max_val = max_val;
    pkt.elapsed_ms = elapsed_ms;

    // 发送结果数据包
    int ret = send(sock,
                reinterpret_cast<const char*>(&pkt),
                sizeof(pkt),
                0);

    // 检查发送是否完整
    if (ret == sizeof(pkt))
        std::cout << "[Send] Result + time sent to server\n";
    else
        std::cerr << "[Error] Send incomplete\n";
}

int main()
{
    // 数据总长度
    const int len = DATANUM;

    // 动态分配浮点数据数组
    float* rawFloatData = new float[len];
    LARGE_INTEGER start, end;

    // 初始化测试数据
    for (size_t i = 0; i < len; ++i) {
        rawFloatData[i] = static_cast<float>(i + 1);
    }
    // 使用系统时间作为随机种子
    unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
    // 洗牌
    std::shuffle(rawFloatData, rawFloatData + len, std::default_random_engine(seed));

    // 初始化 Winsock
    WSADATA wsa;
    std::cout << "[Init] Initializing Winsock..." << std::endl;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // 创建 TCP 套接字
    std::cout << "[Socket] Creating TCP socket..." << std::endl;
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "[Error] Socket creation failed!" << std::endl;
        return -1;
    }

    // 配置服务器地址
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(8888);
    inet_pton(AF_INET, "127.0.0.0", &server.sin_addr);

    // 连接服务器
    std::cout << "[Connect] Waiting for server connection..." << std::endl;
    if (connect(sock, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR)
    {
        std::cerr << "[Error] Connection failed!" << std::endl;
        closesocket(sock);
        WSACleanup();
        return -1;
    }

    // 连接成功
    std::cout << "[Connect] Connection established successfully." << std::endl;
    std::cout << "[Info] You can now send and receive data." << std::endl;
    std::cout << "[Info] Type 'exit' to quit." << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 启动接收与发送线程
    std::cout << "[Recv] Waiting for incoming data..." << std::endl;

    std::thread t1(recvThread, sock);                     // 接收服务器消息
    std::thread t2(sendThread, sock, rawFloatData, len);  // 本地计算并发送结果

    // 等待线程结束
    t1.join();
    t2.join();

    // 关闭套接字并清理 Winsock
    std::cout << "[Close] Closing socket and cleaning up." << std::endl;
    closesocket(sock);
    WSACleanup();

    return 0;
}
