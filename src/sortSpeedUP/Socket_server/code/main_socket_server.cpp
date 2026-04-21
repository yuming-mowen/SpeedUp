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
#include <vector>
#include <algorithm> 
#include <random>    
#include <chrono>
#include "SIMD_mul.h"

// 最大线程数
#define MAX_THREADS 64
// 每个线程处理的数据量
#define SUBDATANUM 1500000
// 总数据量
#define DATANUM (SUBDATANUM * MAX_THREADS)
// 链接 Winsock 库
#pragma comment(lib, "ws2_32.lib")
// 使用 1 字节对齐，保证网络传输结构体布局一致
#pragma pack(push, 1)

// 客户端发送给服务器的结果数据包
struct ResultPacket
{
    float sort_result[DATANUM];        // 客户端计算得到的 sortSpeedUP
    double elapsed_ms;                 // 客户端计算耗时（毫秒）
};
#pragma pack(pop)

// 归并两个有序数组 a 和 b，得到新的有序数组
std::vector<float> mergeSortedArrays(const float* a, int lenA,
                                     const float* b, int lenB)
{
    std::vector<float> result;
    result.reserve(lenA + lenB);  // 预分配空间

    int i = 0, j = 0;
    while (i < lenA && j < lenB)
    {
        if (a[i] <= b[j])
        {
            result.push_back(a[i]);
            i++;
        }
        else
        {
            result.push_back(b[j]);
            j++;
        }
    }

    // 剩余元素
    while (i < lenA)
        result.push_back(a[i++]);
    while (j < lenB)
        result.push_back(b[j++]);

    return result;
}

// 接收线程 + 本地计算线程
void recvThread(SOCKET sock, float* data, int len)
{
    // 本地计算结果
    float* localSort = new float[len];

    // 高精度计时
    LARGE_INTEGER freq, startTime, endTime;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&startTime); // 总计时开始

    // 本地计算线程
    auto computeFunc = [&]() {
        sortSpeedUP(data, len, localSort);
        std::cout << "[Server] Local sorted is complited.\n";
        // std::cout << "[Server] Local sorted result(top 100 data): ";
        // for (int i = 0; i < 100; ++i)
        //     std::cout << localSort[i] << " ";
        // std::cout << std::endl;
    };

    std::thread tCompute(computeFunc);

    // 接收客户端数据
    const int BATCH_SIZE = 1000000;
    std::vector<float> clientData;
    clientData.reserve(len);

    int totalReceived = 0;
    while (totalReceived < len / 3)
    {
        int batchLen = std::min(BATCH_SIZE, len / 3 - totalReceived);
        std::vector<float> batch(batchLen);
        char* p = reinterpret_cast<char*>(batch.data());
        int received = 0;

        while (received < batchLen * sizeof(float))
        {
            int ret = recv(sock, p + received, batchLen * sizeof(float) - received, 0);
            if (ret <= 0)
            {
                std::cerr << "[Server] Client disconnected.\n";
                tCompute.join();
                delete[] localSort;
                return;
            }
            received += ret;
        }

        clientData.insert(clientData.end(), batch.begin(), batch.end());
        totalReceived += batchLen;
        std::cout << "[Server] Received " << totalReceived << "/" << len / 3 << " elements\n";
    }

    // 接收客户端耗时
    double clientElapsed = 0;
    int ret = recv(sock, reinterpret_cast<char*>(&clientElapsed), sizeof(double), 0);
    if (ret == sizeof(double))
        std::cout << "[Server] Client elapsed_ms = " << clientElapsed << " ms\n";
    else
        std::cerr << "[Error] Failed to receive client elapsed_ms\n";

    // 等待本地计算完成
    tCompute.join();

    // 合并排序结果
    std::vector<float> merged = mergeSortedArrays(localSort, len, clientData.data(), clientData.size());

    QueryPerformanceCounter(&endTime);
    double totalElapsed = (endTime.QuadPart - startTime.QuadPart) * 1000.0 / freq.QuadPart;

    std::cout << "[Sort] Overall sorted result(top 100 data): ";
    for (int i = 0; i < 100; ++i)
        std::cout << merged[i] << " ";
    std::cout << std::endl;

    std::cout << "[Time] Total time (recv + local compute + merge) = " 
              << totalElapsed << " ms\n";

    delete[] localSort;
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
        rawFloatData[i] = static_cast<float>(i + 1 + DATANUM / 3);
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
