# ==============================================================================
# llama.cpp 推理入门项目 - CMake 配置文件
# ==============================================================================
# 
# CMake 是一个跨平台的构建系统生成器，用于管理C/C++项目的编译过程。
# 本配置文件教你如何：
# 1. 设置项目基本信息
# 2. 引入外部库（llama.cpp）
# 3. 配置编译选项
# 4. 链接库文件
# 
# 学习要点：
# - cmake_minimum_required: 指定最低CMake版本
# - project: 定义项目名称和使用的语言
# - add_subdirectory: 添加子目录（包含其他CMakeLists.txt）
# - add_executable: 创建可执行文件
# - target_link_libraries: 链接库到目标
# - target_include_directories: 添加头文件搜索路径
# - target_compile_features: 设置C++标准
# 
# Windows 编译环境：Visual Studio / MinGW / MSYS2
# ==============================================================================

# ------------------------------------------------------------------------------
# 1. CMake 版本要求
# ------------------------------------------------------------------------------
# 
# llama.cpp 需要至少 CMake 3.14 以支持：
# - add_link_options() 命令
# - 隐式目标目录功能
# - 其他现代CMake特性
cmake_minimum_required(VERSION 3.14)

# ------------------------------------------------------------------------------
# 2. 项目定义
# ------------------------------------------------------------------------------
# 
# project() 命令定义项目的基本信息：
# - 项目名称：llama_inference_demo
# - 使用语言：C 和 C++ （llama.cpp 同时使用了C和C++）
# - 版本号：可选，这里没有指定
# 
# 该命令会设置一些变量：
# - PROJECT_NAME: 项目名称
# - PROJECT_SOURCE_DIR: 项目源码根目录
# - PROJECT_BINARY_DIR: 项目构建目录
project("llama_inference_demo" C CXX)

# ------------------------------------------------------------------------------
# 3. 输出目录配置
# ------------------------------------------------------------------------------
# 
# 设置编译输出文件的位置，方便管理和查找：
# - CMAKE_RUNTIME_OUTPUT_DIRECTORY: 可执行文件输出目录
# - CMAKE_LIBRARY_OUTPUT_DIRECTORY: 动态库输出目录
# 
# ${CMAKE_BINARY_DIR} 是构建目录（通常是 build/ 文件夹）
# 将所有输出统一放到 build/bin/ 目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ------------------------------------------------------------------------------
# 4. 构建类型配置（Release/Debug）
# ------------------------------------------------------------------------------
# 
# 如果用户没有指定构建类型，默认使用 Release 模式
# - Release: 优化编译，运行速度快，无调试信息
# - Debug: 包含调试信息，运行速度慢，便于调试
# - RelWithDebInfo: 优化编译 + 调试信息
# - MinSizeRel: 最小化二进制文件大小
# 
# MSVC 和 Xcode 会自动设置，所以需要检查
if (NOT XCODE AND NOT MSVC AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

message(STATUS "构建类型: ${CMAKE_BUILD_TYPE}")

# ------------------------------------------------------------------------------
# 5. 添加 llama.cpp 库
# ------------------------------------------------------------------------------
# 
# add_subdirectory() 将另一个包含 CMakeLists.txt 的目录添加到构建系统
# 这里我们添加 llama.cpp 的源码目录，让 CMake 先构建 llama.cpp 库
# 
# 参数说明：
# - 第一个参数：子目录路径（相对于当前CMakeLists.txt）
# - 第二个参数（可选）：在构建目录中的输出路径
# 
# 这会构建 llama.cpp 库，生成以下目标（targets）：
# - llama: llama.cpp 主库
# - ggml: GGML 后端库
# - 其他辅助库和工具
message(STATUS "添加 llama.cpp 库...")
add_subdirectory(tools/llama.cpp)

# ------------------------------------------------------------------------------
# 6. 创建可执行文件目标
# ------------------------------------------------------------------------------
# 
# add_executable() 创建一个可执行文件目标
# 语法：add_executable(<目标名称> <源文件列表>)
# 
# 目标名称：llama_demo
# 源文件：main.cpp
# 
# CMake 会根据平台自动添加可执行文件扩展名：
# - Windows: llama_demo.exe
# - Linux/macOS: llama_demo
message(STATUS "创建可执行文件目标: llama_demo")
add_executable(llama_demo main.cpp)

# ------------------------------------------------------------------------------
# 7. 链接库到可执行文件
# ------------------------------------------------------------------------------
# 
# target_link_libraries() 将库链接到目标
# 语法：target_link_libraries(<目标> <PRIVATE|PUBLIC|INTERFACE> <库列表>)
# 
# 参数说明：
# - llama_demo: 我们的可执行文件目标
# - PRIVATE: 链接库仅用于此目标，不传递给依赖此目标的其他目标
# - llama: llama.cpp 库（在 add_subdirectory 中定义）
# - ${CMAKE_THREAD_LIBS_INIT}: 系统线程库（pthreads, Win32 threads等）
# 
# 为什么需要线程库？
# llama.cpp 使用多线程进行并行计算，需要系统线程库支持
# CMake 会自动检测平台并找到正确的线程库
target_link_libraries(llama_demo PRIVATE llama ${CMAKE_THREAD_LIBS_INIT})

# ------------------------------------------------------------------------------
# 8. 设置 C++ 标准
# ------------------------------------------------------------------------------
# 
# target_compile_features() 为目标设置所需的编译器特性
# 这里要求使用 C++17 标准
# 
# 为什么选择 C++17？
# - llama.cpp 使用了 C++17 的特性（如结构化绑定、if constexpr等）
# - C++17 已经得到广泛支持（MSVC 2017+, GCC 7+, Clang 5+）
# - 提供了更好的性能和更简洁的代码
# 
# PRIVATE 表示这个要求不会传递给其他依赖此目标的目标
target_compile_features(llama_demo PRIVATE cxx_std_17)

# ------------------------------------------------------------------------------
# 9. Windows 特定配置
# ------------------------------------------------------------------------------
# 
# Windows 平台可能需要一些额外的配置
if (WIN32)
    # Windows 控制台程序需要设置子系统
    # 默认情况下已经是 CONSOLE，但为了确保可以显式设置
    # set_target_properties(llama_demo PROPERTIES
    #     WIN32_EXECUTABLE FALSE  # FALSE 表示控制台应用，TRUE 表示 GUI 应用
    # )
    
    # 如果使用 MSVC 编译器，可以设置一些额外的编译选项
    if (MSVC)
        # /utf-8: 使用 UTF-8 编码处理源文件（支持中文注释）
        # /W3: 警告级别3（推荐）
        target_compile_options(llama_demo PRIVATE /utf-8 /W3)
        
        # 对于 Release 构建，可以添加优化选项
        # /O2: 最大化速度优化
        # /Ob2: 内联函数扩展
        if (CMAKE_BUILD_TYPE STREQUAL "Release")
            target_compile_options(llama_demo PRIVATE /O2)
        endif()
    endif()
    
    message(STATUS "Windows 平台配置完成")
endif()

# ------------------------------------------------------------------------------
# 10. 头文件搜索路径（可选）
# ------------------------------------------------------------------------------
# 
# 如果需要显式添加头文件搜索路径，使用 target_include_directories()
# 在我们的情况下，llama 库已经正确导出了头文件路径，通常不需要手动添加
# 
# 示例（如果需要）：
# target_include_directories(llama_demo PRIVATE 
#     ${CMAKE_CURRENT_SOURCE_DIR}/tools/llama.cpp/include
#     ${CMAKE_CURRENT_SOURCE_DIR}/tools/llama.cpp/src
#     ${CMAKE_CURRENT_SOURCE_DIR}/tools/llama.cpp/ggml/include
# )

# ------------------------------------------------------------------------------
# 11. 安装配置（可选）
# ------------------------------------------------------------------------------
# 
# install() 命令配置 "make install" 或 "cmake --install" 的行为
# 这会将编译好的可执行文件安装到系统目录或指定目录
# 
# 对于学习项目，通常不需要安装，直接在 build/bin/ 目录运行即可
# 
# 如果需要安装：
# install(TARGETS llama_demo 
#     RUNTIME DESTINATION bin
#     LIBRARY DESTINATION lib
#     ARCHIVE DESTINATION lib
# )

# ------------------------------------------------------------------------------
# 12. 打印配置总结
# ------------------------------------------------------------------------------
message(STATUS "")
message(STATUS "==== CMake 配置总结 ====")
message(STATUS "项目名称: ${PROJECT_NAME}")
message(STATUS "源码目录: ${CMAKE_SOURCE_DIR}")
message(STATUS "构建目录: ${CMAKE_BINARY_DIR}")
message(STATUS "输出目录: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "C++ 编译器: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ 标准: C++17")
message(STATUS "构建类型: ${CMAKE_BUILD_TYPE}")
message(STATUS "========================")
message(STATUS "")

# ==============================================================================
# CMake 使用指南
# ==============================================================================
# 
# 在 Windows 上构建本项目：
# 
# 方法 1：使用 Visual Studio（推荐）
# ------------------------------------
# 1. 打开 "x64 Native Tools Command Prompt for VS" 或 PowerShell
# 2. cd D:\project\my_project\llama_test
# 3. mkdir build
# 4. cd build
# 5. cmake .. -G "Visual Studio 17 2022" -A x64
#    （如果是 VS 2019，使用 "Visual Studio 16 2019"）
# 6. cmake --build . --config Release
# 7. 运行：bin\Release\llama_demo.exe -m <你的模型路径>
# 
# 方法 2：使用 Ninja（速度更快）
# ------------------------------------
# 1. 安装 Ninja：https://ninja-build.org/
# 2. cd D:\project\my_project\llama_test
# 3. mkdir build
# 4. cd build
# 5. cmake .. -G Ninja -DCMAKE_BUILD_TYPE=Release
# 6. ninja
# 7. 运行：bin\llama_demo.exe -m <你的模型路径>
# 
# 方法 3：使用 MinGW-w64
# ------------------------------------
# 1. 安装 MinGW-w64 或 MSYS2
# 2. cd D:\project\my_project\llama_test
# 3. mkdir build
# 4. cd build
# 5. cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
# 6. mingw32-make
# 7. 运行：bin\llama_demo.exe -m <你的模型路径>
# 
# 常用 CMake 选项：
# ------------------------------------
# -DCMAKE_BUILD_TYPE=Release          # 设置构建类型（Release/Debug）
# -DGGML_CUDA=ON                       # 启用 CUDA 支持（需要 NVIDIA GPU 和 CUDA）
# -DGGML_METAL=ON                      # 启用 Metal 支持（macOS）
# -DGGML_OPENBLAS=ON                   # 启用 OpenBLAS 加速
# -DGGML_BLAS_VENDOR=OpenBLAS          # 指定 BLAS 库
# -DLLAMA_BUILD_TESTS=OFF              # 不构建测试
# -DLLAMA_BUILD_EXAMPLES=OFF           # 不构建示例
# 
# GPU 加速配置（Windows + NVIDIA）：
# ------------------------------------
# cd build
# cmake .. -G "Visual Studio 17 2022" -A x64 -DGGML_CUDA=ON
# cmake --build . --config Release
# 
# 清理构建：
# ------------------------------------
# rm -r build/*                        # 删除所有构建文件
# cmake ..                              # 重新配置
# 
# ==============================================================================
# CMake 常见问题
# ==============================================================================
# 
# Q: 找不到 llama.h 头文件？
# A: 确保 tools/llama.cpp 目录存在且包含完整的 llama.cpp 源码
# 
# Q: 链接错误：找不到 llama 库？
# A: 确保 llama.cpp 子目录被正确添加，检查 CMake 输出日志
# 
# Q: CUDA 编译失败？
# A: 确保安装了 CUDA Toolkit，并且 CMake 能找到 nvcc 编译器
# 
# Q: 编译速度很慢？
# A: llama.cpp 首次编译会比较慢，后续增量编译会快很多
#    使用 -j<N> 选项进行并行编译：cmake --build . -j8
# 
# Q: Windows 上中文乱码？
# A: 源文件使用 UTF-8 编码，MSVC 需要 /utf-8 选项（已配置）
# 
# Q: 运行时找不到 DLL？
# A: Windows 上确保相关 DLL（如 CUDA DLL）在 PATH 中
# 
# ==============================================================================
# 学习资源
# ==============================================================================
# 
# CMake 官方文档：https://cmake.org/documentation/
# llama.cpp 项目：https://github.com/ggerganov/llama.cpp
# GGML 项目：https://github.com/ggerganov/ggml
# 
# 推荐阅读：
# - CMake Tutorial: https://cmake.org/cmake/help/latest/guide/tutorial/
# - Modern CMake: https://cliutils.gitlab.io/modern-cmake/
# - llama.cpp examples: tools/llama.cpp/examples/
# 
# ==============================================================================
