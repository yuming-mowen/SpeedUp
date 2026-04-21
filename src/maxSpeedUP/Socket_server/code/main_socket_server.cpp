// server.cpp
#include <winsock2.h>     
#include <ws2tcpip.h> 
#include <iostream>
#include <thread>
#include <string> 
#include <atomic>
#include <cmath>
#include <Windows.h>
#include <omp.h> 
#include <cfloat>
#include <algorithm> 
#include <random>    
#include <chrono>
#include "SIMD_mul.h"

// 最大线程数
#define MAX_THREADS 64
// 每个线程处理的数据量
#define SUBDATANUM 1000000
// 总数据量
#define DATANUM (SUBDATANUM * MAX_THREADS)
// 链接 Winsock 库
#pragma comment(lib, "ws2_32.lib")
// 使用 1 字节对齐，保证网络传输结构体布局一致
#pragma pack(push, 1)

// 客户端发送给服务器的结果数据包
struct ResultPacket
{
    float  max_val;       // 客户端计算得到的 maxSpeedUP
    double elapsed_ms;    // 客户端计算耗时（毫秒）
};

#pragma pack(pop)


// 接收线程 + 本地计算线程
void recvThread(SOCKET sock, float* data, int len)
{
    // 保存客户端发来的数据包
    ResultPacket clientPkt{};
    std::atomic<bool> clientReceived{false};

    // 保存服务器本地计算结果
    std::atomic<float> localMax{-FLT_MAX};
    std::atomic<bool> localDone{false};

    // 高精度计时相关变量
    LARGE_INTEGER freq, startTime, endTime;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&startTime); // 总计时开始

    // 子线程 1：接收客户端 ResultPacket
    auto recvFunc = [&]() {
        char* p = reinterpret_cast<char*>(&clientPkt);
        const int total = sizeof(ResultPacket);
        int received = 0;

        // 确保完整接收一个 ResultPacket
        while (received < total)
        {
            int ret = recv(sock, p + received, total - received, 0);
            if (ret <= 0)
            {
                std::cout << "[Server] Client disconnected.\n";
                return;
            }
            received += ret;
        }

        // 标记客户端数据接收完成
        clientReceived = true;

        // 输出客户端计算结果
        std::cout << "[Client] max = " << clientPkt.max_val
                  << ", elapsed = " << clientPkt.elapsed_ms << " ms\n";
    };

    // 子线程 2：服务器本地计算 maxSpeedUP
    auto computeFunc = [&]() {
        // 使用 SIMD / OpenMP 加速函数进行本地计算
        localMax = maxSpeedUP(data, len);
        localDone = true;

        // 输出服务器本地计算结果
        std::cout << "[Server] Local maxSpeedUP = " << localMax.load() << "\n";
    };

    // 启动接收线程和计算线程
    std::thread tRecv(recvFunc);
    std::thread tCompute(computeFunc);

    // 等待两个线程结束
    tRecv.join();
    tCompute.join();
    
    // 比较客户端和服务器的最大值
    float finalMax = (localMax > clientPkt.max_val)
                        ? localMax.load()
                        : clientPkt.max_val;

    // 结束总计时
    QueryPerformanceCounter(&endTime);
    double elapsed_ms =
        (endTime.QuadPart - startTime.QuadPart) * 1000.0 / freq.QuadPart;

    // 输出最终对比结果和整体耗时
    std::cout << "[Compare] Overall larger max = " << finalMax << "\n";
    std::cout << "[Time] Total time (recv + local compute) = "
              << elapsed_ms << " ms\n";
}

// 发送线程
void sendThread(SOCKET sock)
{
    std::string msg;
    while (true)
    {
        std::getline(std::cin, msg);
        if (msg == "exit") break;
        send(sock, msg.c_str(), (int)msg.size(), 0);
    }
}

int main()
{
    // 数据总长度
    const int len = DATANUM;

    // 动态分配浮点数据数组
    float* rawFloatData = new float[len];

    LARGE_INTEGER start, end;

    // 初始化数据内容
    for (size_t i = 0; i < len; ++i) {
        rawFloatData[i] = static_cast<float>(i + 1 + SUBDATANUM);
    }
    // 使用系统时间作为随机种子
    unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
    // 洗牌
    std::shuffle(rawFloatData, rawFloatData + len, std::default_random_engine(seed));
    

    // 初始化 Winsock
    WSADATA wsa;
    std::cout << "[Init] Initializing Winsock..." << std::endl;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // 创建监听套接字
    std::cout << "[Socket] Creating listen socket..." << std::endl;
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET)
    {
        std::cerr << "[Error] Failed to create socket." << std::endl;
        WSACleanup();
        return -1;
    }

    // 设置服务器地址结构
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8888);
    addr.sin_addr.s_addr = INADDR_ANY;

    // 绑定端口
    std::cout << "[Bind] Binding to port 8888..." << std::endl;
    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR)
    {
        std::cerr << "[Error] Bind failed." << std::endl;
        closesocket(listenSock);
        WSACleanup();
        return -1;
    }

    // 开始监听
    std::cout << "[Listen] Listening on port 8888..." << std::endl;
    listen(listenSock, 1);

    // 等待客户端连接
    std::cout << "[Accept] Waiting for client connection..." << std::endl;
    SOCKET clientSock = accept(listenSock, nullptr, nullptr);
    if (clientSock == INVALID_SOCKET)
    {
        std::cerr << "[Error] Accept failed." << std::endl;
        closesocket(listenSock);
        WSACleanup();
        return -1;
    }

    // 客户端连接成功
    std::cout << "[Accept] Client connected successfully." << std::endl;
    std::cout << "[Info] Full-duplex communication ready." << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 启动接收与发送线程
    std::cout << "[Recv] Waiting for incoming data..." << std::endl;

    std::thread t1(recvThread, clientSock, rawFloatData, len);
    std::thread t2(sendThread, clientSock);

    // 等待线程结束
    t1.join();
    t2.join();

    // 关闭套接字并清理资源
    std::cout << "[Close] Closing client and listen sockets." << std::endl;
    closesocket(clientSock);
    closesocket(listenSock);

    WSACleanup();
    std::cout << "[Exit] Server shutdown complete." << std::endl;

    return 0;
}
