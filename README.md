# SpeedUP 项目说明

下面以目录树形式列出项目，并在每行标注该文件/目录的目的：

```
base/                      # 基础实现对照组
  code/
    base.h                 # 声明基础接口：sum, max, sort
    base.cpp               # 基础实现（不使用 SIMD/OMP），用于性能对比
    main.cpp               # 使用 base 实现的基准程序入口
  make/
    Makefile               # base 模块的 Makefile（MSYS2/类 Unix 可用）

SpeedUP/                   # 加速实现集合
  mul/                     # 基于 OpenMP 的并行实现
    code/
      mul.h               # 声明 OpenMP 并行接口（sumSpeedUP, maxSpeedUP, sortSpeedUP）
      mul.cpp             # 使用 OpenMP 实现并行求和、并行最大值、并行快速排序
      main.cpp            # 运行 mul 模块的基准示例
    make/
      Makefile           # mul 模块的 Makefile

  SIMD/                    # 使用 SSE 指令的 SIMD 实现
    code/
      SIMD.h              # 声明 SSE 版本接口
      SIMD.cpp            # 使用 xmmintrin SSE 指令实现数学运算与算法加速
      main.cpp            # 运行 SIMD 模块的基准示例
    make/
      Makefile           # SIMD 模块的 Makefile

  SIMD_mul/                # SSE 与 OpenMP 混合实现（高并行度）
    code/
      SIMD_mul.h          # 声明混合实现接口
      SIMD_mul.cpp        # 结合 SSE 与 OpenMP 的并行实现
      main.cpp            # 运行 SIMD_mul 模块的基准示例
    make/
      Makefile           # SIMD_mul 模块的 Makefile

maxSpeedUP/                # 基于网络的客户端/服务器示例，用于分布式比较
  Socket_client/
    code/
      main_socket_client.cpp  # 客户端：启动本地计算并将结果（ResultPacket）发送给服务器
    make/
      Makefile               # 客户端 Makefile

  Socket_server/
    code/
      main_socket_server.cpp  # 服务器：接收客户端 ResultPacket 并与本地计算结果比较
    make/
      Makefile               # 服务器 Makefile

sortSpeedUP/                # 基于网络的客户端/服务器示例，用于分布式比较
  Socket_client/
    code/
      main_socket_client.cpp  # 客户端：启动本地计算并将结果（ResultPacket）发送给服务器
    make/
      Makefile               # 客户端 Makefile

  Socket_server/
    code/
      main_socket_server.cpp  # 服务器：接收客户端 ResultPacket 并与本地计算结果比较
    make/
      Makefile               # 服务器 Makefile

sumSpeedUP/                # 基于网络的客户端/服务器示例，用于分布式比较
  Socket_client/
    code/
      main_socket_client.cpp  # 客户端：启动本地计算并将结果（ResultPacket）发送给服务器
    make/
      Makefile               # 客户端 Makefile

  Socket_server/
    code/
      main_socket_server.cpp  # 服务器：接收客户端 ResultPacket 并与本地计算结果比较
    make/
      Makefile               # 服务器 Makefile
```

快速说明
- `base` 为参考实现；`mul` 使用 OpenMP；`SIMD` 使用 SSE；`SIMD_mul` 结合 SSE 与 OpenMP。
- `SpeedUP` 内每个模块实现三类操作：
  - `sum` / `sumSpeedUP`：计算 sum(log(sqrt(x)))，用于测量逐元素开销。
  - `max` / `maxSpeedUP`：计算按 log(sqrt(x)) 的最大值。
  - `sort` / `sortSpeedUP`：按 log(sqrt(x)) 值进行排序（快速排序实现）。
- `sumSpeedUP` `maxSpeedUP` `sortSpeedUP` 内每个模块实现客户端和服务器端双端代码
  - `Socket_server`：服务器端代码。
  - `Socket_client`：客户端代码。

---

## Base 模块详细 README

- 目的：提供最简单可读的参考实现，用于和优化版本比较性能与正确性。
- 主要文件：
  - `code/base.h`：声明基础接口 `sum`, `max`, `sort`。
  - `code/base.cpp`：朴素实现，不使用 SIMD/OMP，便于验证结果正确性。
  - `code/main.cpp`：基准与示例程序，初始化数据并调用 `base` 实现进行测量。

- 运行提示：适合在低数据规模下用于功能验证；如需性能对比，请与 `SpeedUP` 中的实现在相同输入下运行。

---

## SpeedUP 模块详细 README

下面为 `SpeedUP` 目录下各子模块的简短 README，包含目的和主要文件。

### SpeedUP/mul (OpenMP 并行实现)
- 目的：使用 OpenMP 将数据并行化以加速 `sum`, `max`, `sort` 操作。
- 主要文件：
  - `code/mul.h`：声明接口 `sumSpeedUP`, `maxSpeedUP`, `sortSpeedUP`。
  - `code/mul.cpp`：OpenMP 并行实现，包含并行 quicksort 的 task 分支。
  - `code/main.cpp`：演示/基准程序，初始化数据并运行三个测试。

### SpeedUP/SIMD (SSE 指令实现)
- 目的：使用 SSE 指令（xmmintrin）对浮点运算做向量化加速，减少逐元素开销。
- 主要文件：
  - `code/SIMD.h`：声明 SIMD 版本接口。
  - `code/SIMD.cpp`：实现 `log_ps` 等 SSE 辅助函数，并实现 sum/max/sort。
  - `code/main.cpp`：基准示例程序。

### SpeedUP/SIMD_mul (SSE + OpenMP 混合实现)
- 目的：在向量化基础上加入多线程（OpenMP），在高并行度场景下进一步提高性能。
- 主要文件：
  - `code/SIMD_mul.h`：声明混合实现接口。
  - `code/SIMD_mul.cpp`：结合 SSE（`log_ps`）与 OpenMP 的实现版本。
  - `code/main.cpp`：基准示例，默认会设置线程数并运行测试。

---


## maxSpeedUP 模块详细 README

- 目的：客户端/服务器示例，演示将本地计算结果通过网络传输并在服务器端合并/比较结果。
- 主要文件：
  - `Socket_client/code/main_socket_client.cpp`：客户端程序，执行本地计算并发送 `ResultPacket`。
  - `Socket_server/code/main_socket_server.cpp`：服务器程序，接收客户端 `ResultPacket` 并与本地计算结果比较。
  - 两侧均依赖 `SpeedUP/SIMD_mul` 的实现作为计算函数示例。
- 运行提示：
  - 先启动服务器：`max_server.exe`，再启动客户端：`max_client.exe`（默认使用 127.0.0.1:8888）。
  - 若遇到端口绑定失败，检查端口占用或防火墙。服务器/客户端使用 Winsock，请在 Windows 环境运行。

---

## sortSpeedUP 模块详细 README

- 目的：基于网络的排序示例（客户端/服务器框架），用于演示分布式或远程比较排序结果与耗时。
- 主要文件：
  - `Socket_client/code/main_socket_client.cpp`：客户端，执行排序计算并发送结果/耗时给服务器。
  - `Socket_server/code/main_socket_server.cpp`：服务器，接收客户端数据并与本地排序结果比较。
- 运行提示：与 `maxSpeedUP` 类似，先启动服务器再启动客户端；可在客户端/服务器两端分别调整数据规模测试网络延迟与计算并行度影响。

---

## sumSpeedUP 模块详细 README

- 目的：基于网络的求和示例（客户端/服务器框架），演示分布式求和或将远端计算结果汇总到服务器。
- 主要文件：
  - `Socket_client/code/main_socket_client.cpp`：客户端，执行 `sumSpeedUP` 计算并发送结果与耗时。
  - `Socket_server/code/main_socket_server.cpp`：服务器，接收客户端求和结果并与本地计算比较或汇总。
- 运行提示：注意网络传输采用简单 TCP 数据包结构（`ResultPacket`），确保客户端与服务器的二进制对齐与字节序兼容（Windows 本地测试通常可直接互通）。

---

#  Makefile 说明

- 基本配置:
  - 编译器: GCC (g++)
  - 编译标准: C++11
  - 优化级别: O2（优化执行速度）
  - 并行支持: OpenMP（多线程并行计算）
  - 目标文件: .exe（Windows 可执行文件）
- 依赖库
  - OpenMP: 用于并行计算支持（-fopenmp）
  - Winsock2: Windows 套接字库（-lws2_32）
- 编译目标
  - make 或 make all - 编译生成 .exe
  - make clean - 清理编译生成的文件
  - make rebuild - 重新构建（先清理再编译）
- 编译过程
  - 编译阶段: 分别编译多个源文件为目标文件 .cpp -> .o
  - 链接阶段: 将所有目标文件链接为可执行文件 .exe

---

## 构建
- SpeedUP
  - 将文件 cd 到`SpeedUP\SIMD_mul\make`然后 make，make 之后 .exe 文件会储存在`SpeedUP\SIMD_mul\make\SIMD_mul_test.exe`目录下，之后直接运行 .exe 文件，这部分是为了测试在单机上每一个模块运行所需的时间。以此为例，剩下 mul、SIMD 文件的运行方法相同。

- base
  - 将文件 cd 到`base\make`然后 make，make 之后 .exe 文件会储存在`base\make\base_test.exe`目录下，之后直接运行 .exe 文件.

- maxSpeedUP
  - 运行 sever 时，将文件 cd 到`maxSpeedUP\Socket_server\make`然后 make，make 之后 .exe 文件会储存在`maxSpeedUP\Socket_server\make\server.exe`目录下，之后直接运行 .exe 文件。
  - 运行 client 时，先将`maxSpeedUP\Socket_client\code\main_socket_client.cpp`文件中的 140 行端口号改为和 server 端`maxSpeedUP\Socket_server\code\main_socket_server.cpp`的第 164 行所写端口号，注意该端口号不能已被占用。之后将`maxSpeedUP\Socket_client\code\main_socket_client.cpp`文件中的 141 行 IP 地址改为 server 端的 IP 地址。make 之后会将文件 make 到对应的文件夹下，之后先运行 `server.exe`文件，再运行`client.exe`文件。

- sortSpeedUP
  - 运行 sever 时，将文件 cd 到`sortSpeedUP\Socket_server\make`然后 make，make 之后 .exe 文件会储存在`sortSpeedUP\Socket_server\make\server.exe`目录下，之后直接运行 .exe 文件。
  - 运行 client 时，先将`sortSpeedUP\Socket_client\code\main_socket_client.cpp`文件中的 143 行端口号改为和 server 端文件`sortSpeedUP\Socket_server\code\main_socket_server.cpp`的第 199 行所写端口号，注意该端口号不能已被占用。之后将`sortSpeedUP\Socket_client\code\main_socket_client.cpp`文件中的 144 行 IP 地址改为 server 端的 IP 地址。make 之后会将文件 make 到对应的文件夹下，之后先运行`server.exe`文件，再运行`client.exe`文件。

- sumSpeedUP
  - 运行 sever 时，将文件 cd 到`sumSpeedUP\Socket_server\make`然后 make，make 之后 .exe 文件会储存在`sumSpeedUP\Socket_server\make\server.exe`目录下，之后直接运行 .exe 文件。
  - 运行 client 时，先将`sumSpeedUP\Socket_client\code\main_socket_client.cpp`文件中的 140 行端口号改为和 server 端文件`sumSpeedUP\Socket_server\code\main_socket_server.cpp`的第 161 行所写端口号，注意该端口号不能已被占用。之后将`sumSpeedUP\Socket_client\code\main_socket_client.cpp`文件中的 141 行 IP 地址改为 server 端的 IP 地址。make 之后会将文件 make 到对应的文件夹下，之后先运行`server.exe`文件，再运行`client.exe`文件。

---

## 数据规模修改方式
- 目前的数据规模由各个main函数中的宏定义 `DATANUM` 决定，可以通过修改宏定义数值更改数据规模，具体修改方式如下：
- base : `base\code\mian.cpp` 第11行
- SpeedUP
  - 多线程 : `SpeedUP\mul\code\mian.cpp` 第12行
  - SIMD : `SpeedUP\SIMD\code\mian.cpp` 第11行
  - 多线程 + SIMD : `SpeedUP\SIMD_mul\code\mian.cpp` 第12行
- MaxSpeedUP
  - server : `maxSpeedUP\Socket_server\code\main_socket_server.cpp` 第22行
  - client : `maxSpeedUP\Socket_client\code\main_socket_client.cpp` 第21行
  - 注意 : 本实现需要client和server端 `DATANUM` 数量一致
- SumSpeedUP
  - server : `SumSpeedUP\Socket_server\code\main_socket_server.cpp` 第22行
  - client : `SumSpeedUP\Socket_client\code\main_socket_client.cpp` 第21行
  - 注意 : 本实现需要client和server端 `DATANUM` 数量一致
- SortSpeedUP
  - server : `SortSpeedUP\Socket_server\code\main_socket_server.cpp` 第23行
  - client : `SortSpeedUP\Socket_client\code\main_socket_client.cpp` 第21行
  - 注意 : 本实现需要client端 `DATANUM` 为server端的 1/3

---

## 运行提示
- 若运行 socket 示例，请先启动 `server.exe`，再启动 `client.exe`（默认监听/连接端口为 8888）。
- 若遇到 `Bind failed`，通常为端口被占用或权限/防火墙问题，建议查看端口占用：
```powershell
netstat -ano | findstr ":8888"
Get-NetTCPConnection -LocalPort 8888
```
若被占用可结束占用进程：
```powershell
taskkill /PID <PID> /F
```

---

## 注意事项
- 默认数据规模较大（由 `SUBDATANUM` 与 `MAX_THREADS` 控制），调试时可在 `main.cpp` 中减小以节省内存。
- Windows 编译时：OpenMP 使用 `-fopenmp`（g++）或 `/openmp`（MSVC）；Socket 示例需链接 `ws2_32`。