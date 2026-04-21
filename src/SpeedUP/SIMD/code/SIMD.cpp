#include "SIMD.h"
#include <cmath>
#include <xmmintrin.h>  // SSE相关头文件

// 近似 log(x)，x > 0
static inline __m128 log_ps(__m128 x)
{
    const __m128 one = _mm_set1_ps(1.0f);

    // 提取指数部分
    __m128i ix = _mm_castps_si128(x);
    __m128i exp = _mm_srli_epi32(ix, 23);
    exp = _mm_sub_epi32(exp, _mm_set1_epi32(127));

    // 提取尾数并归一化
    ix = _mm_and_si128(ix, _mm_set1_epi32(0x7FFFFF));
    ix = _mm_or_si128(ix, _mm_set1_epi32(0x3F800000));
    __m128 m = _mm_castsi128_ps(ix);

    // 多项式近似 log(m)
    __m128 y = _mm_sub_ps(m, one);
    __m128 y2 = _mm_mul_ps(y, y);

    __m128 c1 = _mm_set1_ps(0.9999964239f);
    __m128 c2 = _mm_set1_ps(-0.4998741238f);
    __m128 c3 = _mm_set1_ps(0.3317990258f);

    __m128 log_m = _mm_add_ps(
        _mm_add_ps(_mm_mul_ps(c3, y2), _mm_mul_ps(c2, y)),
        _mm_mul_ps(c1, y)
    );

    // e * ln(2)
    __m128 e = _mm_cvtepi32_ps(exp);
    __m128 log2 = _mm_set1_ps(0.69314718056f);

    return _mm_add_ps(log_m, _mm_mul_ps(e, log2));
}

// 浮点数组求和
double sumSpeedUP(const float data[], const int len)
{
    double s = 0.0f;
    int i = 0;

    // 用SSE进行4个浮点数的并行计算
    __m128 vs = _mm_setzero_ps();  // 初始化为零的SSE寄存器，用于累加

    // 处理4的倍数部分
    for (; i <= len - 4; i += 4)
    {
        // 将数据加载到SSE寄存器中，4个浮点数
        __m128 v = _mm_loadu_ps(&data[i]);

        // 计算 sqrtf 和 logf
        v = _mm_sqrt_ps(v);  // 计算每个元素的平方根
        v = log_ps(v);       // 计算每个元素的对数

        // 累加结果
        vs = _mm_add_ps(vs, v);
    }

    // 将SSE寄存器的结果压缩为单个值
    float tmp[4];
    _mm_storeu_ps(tmp, vs);
    s = tmp[0] + tmp[1] + tmp[2] + tmp[3];

    // 处理剩余的元素
    for (; i < len; i++)
    {
        float v = logf(sqrtf(data[i]));
        s += v;
    }

    return s;
}

// 计算最大值
float maxSpeedUP(const float data[], const int len)
{
    if (len <= 0) return 0.0f;
    
    int i = 0;
    
    // 如果数据长度小于4，直接使用原始方法
    if (len < 4) {
        float m = logf(sqrtf(data[0]));
        for (int i = 1; i < len; i++) {
            float v = logf(sqrtf(data[i]));
            if (v > m) m = v;
        }
        return m;
    }
    
    // 使用SSE处理前4个元素初始化最大值
    __m128 v = _mm_loadu_ps(&data[0]);
    v = _mm_sqrt_ps(v);
    v = log_ps(v);
    
    // 提取4个值并找到最大值
    float tmp[4];
    _mm_storeu_ps(tmp, v);
    __m128 m128 = _mm_set1_ps(tmp[0]);
    m128 = _mm_max_ps(m128, _mm_loadu_ps(tmp));
    
    // 处理剩余的4的倍数部分
    for (i = 4; i <= len - 4; i += 4) {
        v = _mm_loadu_ps(&data[i]);
        v = _mm_sqrt_ps(v);
        v = log_ps(v);
        m128 = _mm_max_ps(m128, v);  // 使用SSE并行比较最大值
    }
    
    // 将SSE寄存器的结果压缩为单个最大值
    _mm_storeu_ps(tmp, m128);
    float m = fmaxf(fmaxf(tmp[0], tmp[1]), fmaxf(tmp[2], tmp[3]));
    
    // 处理剩余的元素
    for (; i < len; i++) {
        float v = logf(sqrtf(data[i]));
        if (v > m) m = v;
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
    
    // 使用SSE计算基准值的log(sqrt(x))
    __m128 pivot_vec = _mm_set1_ps(pivot_raw);
    pivot_vec = _mm_sqrt_ps(pivot_vec);
    pivot_vec = log_ps(pivot_vec);
    float pivot;
    _mm_store_ss(&pivot, pivot_vec);

    while (i <= j)
    {
        // 左边：找到 >= pivot 的元素
        while (i <= right) {  // 修改这里：使用 right 而不是 j
            // 使用SSE计算log(sqrt(arr[i]))
            __m128 vi = _mm_set1_ps(arr[i]);
            vi = _mm_sqrt_ps(vi);
            vi = log_ps(vi);
            float vi_scalar;
            _mm_store_ss(&vi_scalar, vi);
            
            if (vi_scalar >= pivot) break;  // 找到 >= pivot 的元素
            i++;
        }

        // 右边：找到 <= pivot 的元素
        while (j >= left) {  // 修改这里：使用 left 而不是 j
            // 使用SSE计算log(sqrt(arr[j]))
            __m128 vj = _mm_set1_ps(arr[j]);
            vj = _mm_sqrt_ps(vj);
            vj = log_ps(vj);
            float vj_scalar;
            _mm_store_ss(&vj_scalar, vj);
            
            if (vj_scalar <= pivot) break;  // 找到 <= pivot 的元素
            j--;
        }

        if (i <= j)
        {
            // 交换元素
            swap_float(arr[i], arr[j]);
            i++;
            j--;
        }
    }
    // 递归排序
    if (left < j) quick_sort(arr, left, j);
    if (i < right) quick_sort(arr, i, right);
}

// 排序
void sortSpeedUP(const float data[], const int len, float result[])
{
    // 拷贝原始数据
    for (int i = 0; i < len; ++i)
    {
        result[i] = data[i];
    }

    // 按 log(sqrt(x)) 排序
    quick_sort(result, 0, len - 1);
}
