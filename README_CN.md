<div align="center">

# FishLogger
>一款**轻量**且**高效**的异步日志库，~~，干翻spdlog。~~

![Version](https://img.shields.io/badge/version-0.2-5a6b7e)  
[![License](https://img.shields.io/badge/license-Apache--2.0-4a90d9)](LICENSE)

[![C/C++](https://img.shields.io/badge/C%2FC%2B%2B-26-00599C?logo=c%2B%2B&logoColor=white)](https://isocpp.org)


[English](README.md) | 简体中文

</div>

## ✨ Instruction
一款**轻量高效**的 C++ 异步日志库。支持跨平台（Windows/Linux），主要满足项目日志的常规需求，如日志输出、滚动归档、级别过滤等。代码简洁、易于集成，无冗余依赖。使用 C++26 标准，遵循 Apache License 2.0 开源协议。

## 先刷重点


一款**真正实用**的 C++ 异步日志库。
- 6 种日志级别，支持动态过滤
- 控制台彩色输出，文件输出无乱码
- 按文件大小自动日志滚动，不覆盖旧日志
- 异步输出，不阻塞业务逻辑
- 线程安全、空指针防护、日志不丢失
- 兼容 C++26 标准，适配最新 C++ 特性（参考 isocpp.org）
- 遵循 Apache License 2.0 开源协议，合规即可免费使用、复制和分发


## 🚀 快速上手

### 环境要求
- **编译器版本**：clang++ 22+、最新版 GCC、最新版 MSVC（必须支持 C++23+）
- **操作系统**：Windows 10+、Linux Ubuntu 18.04+

### 集成与编译
本项目主要提供 `fishlogger.hpp` 头文件，直接在代码中包含该文件即可使用。

编译示例：
```powershell
clang++ -o test -Wall -std=c++26 -stdlib=libc++ -fexperimental-library -I./thirdparty/fmt -I./src your_code.cpp
```

### 初始化与使用

```cpp
#include "fishlogger.hpp"
#include <iostream>

using namespace std;
using namespace FishLogger;

int main(int argc, char* argv[]) {
    // 创建日志对象。
    g_logger = make_unique<Logger>("a.log");;
    // 选项：将日志输出至控制台。
    Logger::output_to_console = true;
    // 选项：过滤掉详细级别（verbose）以下的日志。
    Logger::minimum_log_type = Logger::LogType::_VERBOSE_;
    // 选项：设置文件最大容量
    // 超出阈值时，自动创建新日志文件
    Logger::max_file_size_mb = 10; // 10 MB
    // 选项：日志关键字过滤开关
    // 若日志内容包含指定关键字，将被自动忽略
    Logger::filter_keywords = {"apple", "banana", "orange"};

    // 测试
    LOG_INFO("info test");
    LOG_VERBOSE("verbose test");
    LOG_ERROR("error test");
    LOG_WARNING("warning test");
    LOG_DEBUG("debug test");
    LOG_FATAL("fatal test");
    // 支持format语法
    LOG_INFO("hello, {}", "world!");
    LOG_VERBOSE("February has {} days", 28);
    LOG_ERROR("{} is wonderful!", "FishLogger");

    return 0;
}
```
*提示：在Windows平台下，如果在编译或使用时遇到困难，可以直接下载build文件。此项目未在.gitignore里添加build的相关忽略。链接：[test.exe](build/test.exe)*

## 🔧 核心配置
- 日志级别控制：设置最低日志级别，过滤无关日志
- 日志滚动：修改 `max_file_size_mb` 调整滚动阈值（单位：MB）
- 关键字过滤：添加过滤词，跳过包含指定关键字的日志
- 彩色输出：控制台按日志级别自动配色，文件输出自动过滤颜色转义字符

## 📃 许可证
[Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0)
许可证详细条款：
本库基于 Apache License 2.0 分发，允许**免费使用、复制与分发**，但需保留版权声明及许可信息。完整许可条款请参阅 Apache License 2.0 官方文档。

## 结语
感谢阅读 😊！如果喜欢这个项目，还请点亮 Star🌟，您的支持是我持续开发的动力。

<div align="center">

# 感谢观看
</div>

<!-- 
既然都在看注释了，不如点个亮眼的 Star 支持一下吧？
-->
