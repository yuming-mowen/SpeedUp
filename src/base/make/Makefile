# 编译器
CXX = g++

# 编译选项
CXXFLAGS = -O2 -std=c++11 -Wall

# 目录定义
SRC_DIR = ../code
BUILD_DIR = .

# 目标文件
TARGET = $(BUILD_DIR)/base_test.exe

# 源文件
SRCS = $(SRC_DIR)/main.cpp $(SRC_DIR)/base.cpp

# 目标文件（去掉路径，放在当前目录）
OBJS = $(notdir $(SRCS:.cpp=.o))
OBJS_WITH_PATH = $(addprefix $(BUILD_DIR)/, $(OBJS))

# 头文件
HEADERS = $(SRC_DIR)/base.h

# 默认目标
all: $(TARGET)

# 链接：将所有.o文件链接成可执行文件
$(TARGET): $(OBJS_WITH_PATH)
	$(CXX) $(CXXFLAGS) -o $@ $^

# 编译main.o
$(BUILD_DIR)/main.o: $(SRC_DIR)/main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 编译base.o
$(BUILD_DIR)/base.o: $(SRC_DIR)/base.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 清理
clean:
	del /Q /F base_test.exe *.o 2>nul

# 重新构建
rebuild: clean all
