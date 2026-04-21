# 编译器
CXX = g++

# 编译选项
CXXFLAGS = -O2 -std=c++11 -Wall -fopenmp -I ../../../SpeedUP/SIMD_mul/code
LIBS = -fopenmp -lws2_32 

# 目录定义
SRC_DIR = ../code
SRC_SPEEDUP_DIR = ../../../SpeedUP/SIMD_mul/code
BUILD_DIR = .

# 目标文件
TARGET = $(BUILD_DIR)/client.exe

# 源文件
SRCS = $(SRC_DIR)/main_socket_client.cpp $(SRC_SPEEDUP_DIR)/SIMD_mul.cpp

# 目标文件（去掉路径，放在当前目录）
OBJS = $(notdir $(SRCS:.cpp=.o))
OBJS_WITH_PATH = $(addprefix $(BUILD_DIR)/, $(OBJS))

# 头文件
HEADERS = $(SRC_SPEEDUP_DIR)/SIMD_mul.h

# 默认目标
all: $(TARGET)

# 链接：将所有.o文件链接成可执行文件
$(TARGET): $(OBJS_WITH_PATH)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

# 编译main.o
$(BUILD_DIR)/main_socket_client.o: $(SRC_DIR)/main_socket_client.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@ $(LIBS)

# 编译SIMD_mul.o
$(BUILD_DIR)/SIMD_mul.o: $(SRC_SPEEDUP_DIR)/SIMD_mul.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 清理
clean:
	del /Q /F client.exe *.o 2>nul

# 重新构建
rebuild: clean all
