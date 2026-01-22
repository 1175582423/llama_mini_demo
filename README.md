# llama.cpp 交互式对话教学项目 🤖

这是一个基于 llama.cpp 库的 C++ 交互式对话示例项目，专门为学习如何使用 llama.cpp 构建对话系统而设计。

## 项目特点 ✨

- ✅ **交互式对话模式**：支持多轮对话，像 ChatGPT 一样使用
- ✅ **聊天模板支持**：自动识别和应用模型的聊天格式
- ✅ **KV 缓存复用**：智能优化，多轮对话速度提升 10-100 倍
- ✅ **UTF-8 中文支持**：完美显示中文，无乱码
- ✅ **详细教学注释**：超过 500 行中文注释，覆盖每个关键步骤
- ✅ **Windows 平台优化**：专门针对 Windows 环境优化
- ✅ **完整的构建说明**：从零开始的完整教程

## 项目结构

```
llama_test/
├── main.cpp              # 主程序文件（带详细教学注释）
├── CMakeLists.txt        # CMake 构建配置（带详细说明）
├── README.md             # 本文件
├── tools/
│   └── llama.cpp/        # llama.cpp 库源码
└── build/                # 构建输出目录
    └── bin/
        └── Release/
            ├── llama_demo.exe    # 编译好的可执行文件
            ├── llama.dll         # llama 库
            ├── ggml.dll          # GGML 后端库
            ├── ggml-base.dll     # GGML 基础库
            └── ggml-cpu.dll      # CPU 后端
```

## 学习内容 📚

通过本项目，你将学习到：

1. **llama.cpp 核心概念**
   - 模型加载和参数配置
   - 词汇表 (Vocabulary) 的使用
   - 上下文 (Context) 的初始化和管理
   - 批处理 (Batch) 机制
   - 采样 (Sampling) 策略

2. **对话系统核心技术** ⭐ 新增
   - **聊天模板 (Chat Template)**：模型对话格式化的关键
   - **消息历史管理**：保持多轮对话上下文
   - **KV 缓存复用**：避免重复计算，大幅提升性能
   - **交互式输入循环**：实现实时对话体验

3. **文本生成流程**
   - 提示词的分词 (Tokenization)
   - 模型解码 (Decode)
   - token 采样和生成
   - 自回归生成循环

4. **跨平台开发**
   - Windows UTF-8 控制台配置
   - ANSI 转义序列支持（彩色输出）
   - 跨平台代码编写技巧

5. **性能优化**
   - GPU 加速配置
   - 量化模型的使用
   - KV 缓存机制
   - 批处理优化

6. **CMake 构建系统**
   - 跨平台构建配置
   - 库链接和依赖管理
   - 编译器特性设置

## 环境要求

### 必需
- Windows 10/11 (64位)
- CMake 3.14 或更高版本
- 以下任一编译器：
  - Visual Studio 2019/2022 (推荐)
  - MinGW-w64
  - MSYS2

### 可选（用于 GPU 加速）
- NVIDIA GPU + CUDA Toolkit 11.0+
- AMD GPU + ROCm
- Intel GPU + SYCL

## 快速开始

### 1. 克隆或确保项目完整

确保 `tools/llama.cpp` 目录包含完整的 llama.cpp 源码。

### 2. 准备模型

下载一个 GGUF 格式的量化模型，例如：
- [Qwen2.5 系列](https://huggingface.co/Qwen)
- [Llama 系列](https://huggingface.co/meta-llama)
- [其他 GGUF 模型](https://huggingface.co/models?search=gguf)

推荐初学者使用小模型（如 1B-3B 参数）：
- Qwen2.5-1.5B-Instruct (Q4_K_M 约 1GB)
- Llama-3.2-1B (Q4_0 约 700MB)

### 3. 编译项目（已完成）

本项目已经编译完成，可执行文件位于 `build/bin/Release/llama_demo.exe`

如需重新编译：

```powershell
# 清理 build 目录
rm -r build/*

# 配置 CMake (使用 Visual Studio)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64

# 编译（Release 模式，8 线程并行）
cmake --build build --config Release -j 8
```

### 4. 运行对话程序 🚀

```powershell
# 基本用法（启动交互式对话）
.\build\bin\Release\llama_demo.exe -m <模型路径>

# 指定上下文大小和 GPU 层数
.\build\bin\Release\llama_demo.exe -m model.gguf -c 8192 -ngl 32

# 纯 CPU 模式（无 GPU）
.\build\bin\Release\llama_demo.exe -m model.gguf -ngl 0
```

### 参数说明

| 参数 | 说明 | 默认值 |
|------|------|--------|
| `-m` | 模型文件路径（必需） | 无 |
| `-c` | 上下文大小（影响可记忆的对话轮次） | 4096 |
| `-ngl` | GPU 加速层数（0=纯CPU，99=全GPU） | 99 |

**注意**：不再需要在命令行指定提示词，程序启动后会进入交互式对话模式！

### 运行示例

```powershell
# 示例 1：基本对话（使用默认设置）
.\build\bin\Release\llama_demo.exe -m D:\models\qwen2-7b-instruct-q4.gguf

# 示例 2：长对话模式（更大的上下文）
.\build\bin\Release\llama_demo.exe -m D:\models\qwen2-7b-instruct-q4.gguf -c 8192

# 示例 3：纯 CPU 推理（无 GPU）
.\build\bin\Release\llama_demo.exe -m model.gguf -ngl 0 -c 4096

# 示例 4：GPU 加速（指定 32 层）
.\build\bin\Release\llama_demo.exe -m model.gguf -ngl 32 -c 4096
```

### 对话使用说明

程序启动后会显示：

```
================================================
  交互式对话模式
================================================
输入消息后按回车发送
输入空行（直接按回车）退出程序
================================================

用户> 
```

**使用方式：**
1. 在 `用户>` 提示符后输入你的问题
2. 按回车发送
3. 等待助手回复（会以流式方式显示）
4. 继续输入下一个问题
5. 输入空行（直接按回车）退出程序

**示例对话：**
```
用户> 你好，请介绍一下你自己
助手> 你好！我是通义千问，由阿里云开发的大型语言模型...

用户> 你能做什么？
助手> 我可以帮你回答问题、写作、翻译、编程...

用户> [直接按回车退出]
再见！👋
```

## 代码学习指南 📖

### 推荐阅读顺序

1. **main.cpp（核心代码，约 750 行）** - 从头到尾仔细阅读
   - 第 1-100 行：Windows UTF-8 设置和参数解析
   - 第 101-250 行：模型、上下文、采样器初始化
   - 第 251-350 行：⭐ **聊天模板和消息历史**（对话系统核心）
   - 第 351-650 行：⭐ **对话循环和 KV 缓存复用**（性能关键）
   - 第 651-750 行：学习总结和常见问题

2. **重点学习模块**
   - **setup_console_utf8()**：Windows UTF-8 配置
   - **聊天模板应用**：`llama_chat_apply_template()`
   - **KV 缓存复用**：`prev_len` 机制
   - **自回归生成循环**：流式输出实现

3. **CMakeLists.txt** - 学习如何配置构建系统
   - 了解如何引入外部库
   - 掌握常用 CMake 命令
   - 学习跨平台配置技巧

4. **官方示例对比学习**
   - `tools/llama.cpp/examples/simple/simple.cpp`（单次推理）
   - `tools/llama.cpp/examples/simple-chat/simple-chat.cpp`（对话系统）
   - 理解本项目如何结合两者的优点

### 关键代码片段解析

#### 1. Windows UTF-8 支持（解决中文乱码）
```cpp
#ifdef _WIN32
    // 设置控制台输入输出代码页为 UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    // 启用 ANSI 转义序列支持（彩色输出）
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
#endif
```

#### 2. 聊天模板应用（对话系统核心）⭐
```cpp
// 获取模型的聊天模板
const char * chat_template = llama_model_chat_template(model, nullptr);

// 将消息历史格式化为模型期望的格式
// 例如：<|im_start|>user\n你好<|im_end|>\n<|im_start|>assistant\n
int new_len = llama_chat_apply_template(
    chat_template,           // 模板
    messages.data(),         // 消息历史
    messages.size(),         // 消息数量
    true,                    // 添加助手提示符
    formatted.data(),        // 输出缓冲区
    formatted.size()         // 缓冲区大小
);
```

#### 3. KV 缓存复用（性能优化关键）⭐
```cpp
// prev_len 记录上一轮已处理的长度
// 本轮只处理新增部分：formatted[prev_len, new_len)
std::string prompt(formatted.begin() + prev_len, formatted.begin() + new_len);

// 分词并解码（只处理新增部分）
llama_tokenize(...);
llama_decode(ctx, batch);

// 生成完成后，更新 prev_len 为当前总长度
prev_len = llama_chat_apply_template(...);
```

**性能对比：**
- 不使用缓存：轮次 3 需要重复计算轮次 1+2 的内容，非常慢
- 使用缓存：轮次 3 只计算新增部分，速度提升 10-100 倍！

#### 4. 对话循环
```cpp
while (true) {
    // 1. 获取用户输入
    std::getline(std::cin, user_input);
    if (user_input.empty()) break;  // 空行退出
    
    // 2. 添加到消息历史
    messages.push_back({"user", strdup(user_input.c_str())});
    
    // 3. 应用聊天模板
    llama_chat_apply_template(...);
    
    // 4. 分词并生成
    llama_tokenize(...);
    while (true) {
        new_token_id = llama_sampler_sample(smpl, ctx, -1);
        if (llama_vocab_is_eog(vocab, new_token_id)) break;
        // 流式输出
        printf("%s", piece.c_str());
        fflush(stdout);
    }
    
    // 5. 保存助手回复
    messages.push_back({"assistant", strdup(response.c_str())});
}
```

## GPU 加速配置

### NVIDIA GPU (CUDA)

```powershell
# 重新配置并编译
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGGML_CUDA=ON
cmake --build build --config Release -j 8
```

运行时会自动使用 GPU 加速（前提是 `-ngl` 参数 > 0）。

### AMD GPU (ROCm)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGGML_HIPBLAS=ON
cmake --build build --config Release -j 8
```

### 性能对比

| 配置 | 推理速度（tokens/s）| 适用场景 |
|------|---------------------|----------|
| 纯 CPU | 5-15 | 小模型、测试 |
| GPU 加速 | 30-100+ | 生产环境、大模型 |
| 量化 + GPU | 50-150+ | 最佳性能 |

## 常见问题 ❓

### Q: 编译时出现 "找不到 llama.h" 错误？
**A:** 确保 `tools/llama.cpp` 目录存在且包含完整源码。

### Q: 运行时提示 "找不到 DLL"？
**A:** 确保在 `build/bin/Release` 目录下运行，或将所需 DLL 复制到可执行文件目录。

### Q: 中文输出乱码？
**A:** 新版本已内置 UTF-8 支持，应该不会再乱码。如果仍然乱码：
```powershell
# Windows CMD/PowerShell
chcp 65001
```

### Q: 模型输出的内容不符合预期（输出选择题、奇怪文本）？
**A:** 这是因为没有使用聊天模板！确保：
1. ✅ 使用的是 Instruct/Chat 版本的模型（如 `qwen2-7b-instruct`）
2. ✅ 模型文件包含聊天模板（大多数 GGUF 模型都有）
3. ✅ 使用新版本的对话程序（已自动应用聊天模板）

**错误示例：**
```
# 旧版本：直接分词 "你好"
提示词：你好 → 模型不理解 → 输出奇怪内容
```

**正确示例：**
```
# 新版本：使用聊天模板
提示词：<|im_start|>user\n你好<|im_end|>... → 模型理解 → 正常回复
```

### Q: 推理速度很慢？
**A:** 尝试以下优化：
1. ✅ 启用 GPU 加速（`-ngl 32` 或更高）
2. ✅ 使用量化模型（Q4_0, Q4_K_M 等）
3. ✅ 确保在 Release 模式编译
4. ✅ 多轮对话应该很快（KV 缓存复用）

### Q: 多轮对话时，后面的回复比第一次慢？
**A:** 正常现象，因为：
- 第一轮：只需处理用户输入
- 后续轮：需要处理历史 + 用户输入
- 但有 KV 缓存复用，速度已经优化很多

### Q: 上下文不足/对话轮次太少？
**A:** 增大 `-c` 参数：
```powershell
# 默认 4096，可以增大到 8192 或更高
.\llama_demo.exe -m model.gguf -c 8192
```

### Q: 内存不足？
**A:** 减小上下文或使用更小的模型：
- 减小 `-c` 参数（如 `-c 2048`）
- 选择更小参数量的模型（1B-3B）
- 使用更激进的量化（Q4_0, Q3_K）

### Q: 如何退出程序？
**A:** 在 `用户>` 提示符处直接按回车（输入空行）即可退出。

## 进阶学习

完成本项目后，你可以：

1. **实现对话系统**
   - 参考 `simple-chat.cpp`
   - 添加多轮对话支持
   - 实现聊天模板

2. **批量推理**
   - 参考 `batched.cpp`
   - 同时处理多个请求
   - 提高吞吐量

3. **高级采样策略**
   - 实现 temperature 采样
   - 添加 top-p, top-k
   - 重复惩罚 (repetition penalty)

4. **流式输出**
   - 实现 token-by-token 流式返回
   - 添加停止词检测
   - 优化用户体验

5. **模型微调和转换**
   - 学习 GGUF 格式转换
   - 理解量化技术
   - 自定义模型

## 参考资源

- [llama.cpp GitHub](https://github.com/ggerganov/llama.cpp)
- [GGML 文档](https://github.com/ggerganov/ggml)
- [CMake 官方教程](https://cmake.org/cmake/help/latest/guide/tutorial/)
- [Hugging Face 模型库](https://huggingface.co/models?library=gguf)

## 许可证

本教学项目遵循 MIT 许可证。llama.cpp 库遵循其原始许可证。

## 贡献

欢迎提交问题和改进建议！

---

**祝学习愉快！** 🎉

如有疑问，请参考代码中的详细注释或查阅官方文档
