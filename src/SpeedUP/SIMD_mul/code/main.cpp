#include <iostream>
#include <cmath>
#include <Windows.h>
#include <omp.h>
#include <algorithm> 
#include <random>    
#include <chrono>
#include "SIMD_mul.h"

#define MAX_THREADS 64
#define SUBDATANUM 2000000
#define DATANUM (SUBDATANUM * MAX_THREADS)

static double freqInvMs = []{
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return 1000.0 / f.QuadPart;
}();

int main()
{
    omp_set_num_threads(MAX_THREADS); 

    const int len = DATANUM;
    float* rawFloatData = new float[len];
    LARGE_INTEGER start, end;

    // 数据初始化
    for (size_t i = 0; i < len; ++i) {
        rawFloatData[i] = static_cast<float>(i + 1);
    }
    // 使用系统时间作为随机种子
    unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
    // 洗牌
    std::shuffle(rawFloatData, rawFloatData + len, std::default_random_engine(seed));
    
    // 求和测试
    QueryPerformanceCounter(&start);
    double s = sumSpeedUP(rawFloatData, len);
    std::cout << "sum = " << s << std::endl;
    QueryPerformanceCounter(&end);
    std::cout << "Elapsed(sum): " << (end.QuadPart - start.QuadPart) * freqInvMs << " ms\n";
    std::cout << "----------------------------------------" << std::endl;

    // 求最大值测试
    QueryPerformanceCounter(&start);
    float m = maxSpeedUP(rawFloatData, len);
    std::cout << "max = " << m << std::endl;
    QueryPerformanceCounter(&end);
    std::cout << "Elapsed(max): " << (end.QuadPart - start.QuadPart) * freqInvMs << " ms\n";
    std::cout << "----------------------------------------" << std::endl;

    // 排序测试
    float* result = new float[len];
    QueryPerformanceCounter(&start);
    sortSpeedUP(rawFloatData, len, result);
    std::cout << "sorted result(top 100 data): " << std::endl;
    for (int i = 0; i < 100; ++i)
    {
        std::cout << result[i] << " ";
    }
    std::cout << std::endl;
    QueryPerformanceCounter(&end);
    std::cout << "Elapsed(sort): " << (end.QuadPart - start.QuadPart) * freqInvMs << " ms\n";

    return 0;
}
