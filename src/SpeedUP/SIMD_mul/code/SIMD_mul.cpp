#include "SIMD_mul.h"
#include <cmath>
#include <xmmintrin.h>  // SSE相关头文件
#include <omp.h>
#include <cfloat>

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


double sumSpeedUP(const float data[], const int len)
{
    double global_sum = 0.0;

    #pragma omp parallel
    {
        __m128 vs = _mm_setzero_ps();   // 每个线程私有
        double local_sum = 0.0;

        int tid = omp_get_thread_num();
        int nt  = omp_get_num_threads();

        // 每个线程处理一段
        int chunk = (len / nt) & ~3;    // 对齐到 4
        int start = tid * chunk;
        int end   = (tid == nt - 1) ? len : start + chunk;

        int i = start;

        // SIMD 主循环
        for (; i <= end - 4; i += 4)
        {
            __m128 v = _mm_loadu_ps(&data[i]);
            v = _mm_sqrt_ps(v);
            v = log_ps(v);
            vs = _mm_add_ps(vs, v);
        }

        // SIMD → 标量
        float tmp[4];
        _mm_storeu_ps(tmp, vs);
        local_sum += tmp[0] + tmp[1] + tmp[2] + tmp[3];

        // 尾部
        for (; i < end; i++)
        {
            local_sum += logf(sqrtf(data[i]));
        }

        // 线程归约
        #pragma omp atomic
        global_sum += local_sum;
    }

    return global_sum;
}

// 计算最大值
float maxSpeedUP(const float data[], const int len)
{
    if (len <= 0) return 0.0f;

    float global_max = -FLT_MAX;

    #pragma omp parallel
    {
        __m128 vmax = _mm_set1_ps(-FLT_MAX); // 每个线程私有 SSE 最大值
        float local_max = -FLT_MAX;

        int tid = omp_get_thread_num();
        int nt  = omp_get_num_threads();

        // 每线程处理一段，长度对齐到 4
        int chunk = (len / nt) & ~3;
        int start = tid * chunk;
        int end   = (tid == nt - 1) ? len : start + chunk;

        int i = start;

        // SIMD 主循环
        for (; i <= end - 4; i += 4)
        {
            __m128 v = _mm_loadu_ps(&data[i]);
            v = _mm_sqrt_ps(v);
            v = log_ps(v);
            vmax = _mm_max_ps(vmax, v);
        }

        // SSE → 标量
        float tmp[4];
        _mm_storeu_ps(tmp, vmax);
        local_max = fmaxf(
                        fmaxf(tmp[0], tmp[1]),
                        fmaxf(tmp[2], tmp[3])
                    );

        // 处理尾部
        for (; i < end; i++)
        {
            float v = logf(sqrtf(data[i]));
            if (v > local_max) local_max = v;
        }

        // 线程间最大值归并
        #pragma omp critical
        {
            if (local_max > global_max)
                global_max = local_max;
        }
    }

    return global_max;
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
    const int threshold = 10000; // 小于阈值不创建任务，避免线程开销
    if (left >= right) return;

    int i = left;
    int j = right;

    // 中间值作为基准
    float pivot_raw = arr[(left + right) / 2];
    __m128 pivot_vec = _mm_set1_ps(pivot_raw);
    pivot_vec = _mm_sqrt_ps(pivot_vec);
    pivot_vec = log_ps(pivot_vec);
    float pivot;
    _mm_store_ss(&pivot, pivot_vec);

    while (i <= j)
    {
        // 左边
        while (i <= right)
        {
            __m128 vi = _mm_set1_ps(arr[i]);
            vi = _mm_sqrt_ps(vi);
            vi = log_ps(vi);
            float vi_scalar;
            _mm_store_ss(&vi_scalar, vi);

            if (vi_scalar >= pivot) break;
            i++;
        }

        // 右边
        while (j >= left)
        {
            __m128 vj = _mm_set1_ps(arr[j]);
            vj = _mm_sqrt_ps(vj);
            vj = log_ps(vj);
            float vj_scalar;
            _mm_store_ss(&vj_scalar, vj);

            if (vj_scalar <= pivot) break;
            j--;
        }

        if (i <= j)
        {
            swap_float(arr[i], arr[j]);
            i++;
            j--;
        }
    }

    // 并行递归
    if (right - left > threshold)
    {
        #pragma omp task firstprivate(arr, left, j)
        quick_sort(arr, left, j);

        #pragma omp task firstprivate(arr, i, right)
        quick_sort(arr, i, right);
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
    // 按 log(sqrt(x)) 排序
    #pragma omp parallel
    {
        #pragma omp single nowait
        {
            quick_sort(result, 0, len - 1);
        }
    }
   
}
