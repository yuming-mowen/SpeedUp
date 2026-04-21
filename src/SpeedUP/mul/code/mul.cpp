#include "mul.h"
#include <cmath>
#include <omp.h>
#define QS_PARALLEL_THRESHOLD 100000  // 小于该规模用串行

// 浮点数组求和
double sumSpeedUP(const float data[], const int len)
{
    double s = 0.0f;
    #pragma omp parallel for reduction(+:s) schedule(static)
    for (int i = 0; i < len; i++)
    {
    
        // 实时计算 log(sqrt(x))
        float v = logf(sqrtf(data[i]));
        s += v;
    }
    return s;
}

// 计算最大值
float maxSpeedUP(const float data[], const int len)
{
    if (len <= 0) return 0.0f;

    float m = logf(sqrtf(data[0]));
    #pragma omp parallel for reduction(max:m) schedule(static)
    for (int i = 1; i < len; i++)
    {
        float v = logf(sqrtf(data[i]));
        if (v > m)
            m = v;
    }
    return m;
}

// 交换
static void swap_float(float &a, float &b)
{
    float tmp = a;
    a = b;
    b = tmp;
}

// 快速排序
static void quick_sort(float arr[], int left, int right)
{
    if (left >= right) return;

    int i = left;
    int j = right;

    // 中间值作为基准
    float pivot_raw = arr[(left + right) / 2];
    float pivot = logf(sqrtf(pivot_raw));

    while (i <= j)
    {
        while (logf(sqrtf(arr[i])) < pivot) i++;
        while (logf(sqrtf(arr[j])) > pivot) j--;

        if (i <= j)
        {
            swap_float(arr[i], arr[j]);
            i++;
            j--;
        }
    }
    // 左右区间并行（仅当区间足够大）
    if (right - left > QS_PARALLEL_THRESHOLD)
    {
        #pragma omp task
        {
            quick_sort(arr, left, j);
        }

        #pragma omp task
        {
            quick_sort(arr, i, right);
        }

        #pragma omp taskwait
    }
    else
    {
        if (left < j) quick_sort(arr, left, j);
        if (i < right) quick_sort(arr, i, right);
    }
}


// 排序
void sortSpeedUP(const float data[], const int len, float result[])
{
    // 拷贝原始数据
    for (int i = 0; i < len; ++i)
    {
        result[i] = data[i];
    }


 #pragma omp parallel
    {
        #pragma omp single nowait
        {
            quick_sort(result, 0, len - 1);
        }
    }
   
}
