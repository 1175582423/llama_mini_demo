/*
 * ============================================================================
 * llama.cpp 交互式对话推理示例
 * ============================================================================
 * 
 * 本程序演示了如何使用 llama.cpp 库构建一个交互式对话系统。
 * 这是一个教学示例，结合了 simple 和 simple-chat 两个官方示例的特点。
 * 
 * 主要学习要点：
 * 1. 模型加载和参数配置
 * 2. 聊天模板 (Chat Template) 的使用 ⭐ 新增
 * 3. 上下文 (Context) 的初始化和管理
 * 4. 提示词 (Prompt) 的分词 (Tokenization)
 * 5. 批处理 (Batch) 和解码 (Decode)
 * 6. 采样 (Sampling) 策略
 * 7. 交互式对话循环 ⭐ 新增
 * 8. 消息历史管理 ⭐ 新增
 * 9. KV 缓存复用优化 ⭐ 新增
 * 
 * 编译环境：Windows + CMake + MSVC/MinGW
 * ============================================================================
 */

#include "llama.h"        // llama.cpp 核心头文件
#include <cstdio>         // C 标准输入输出
#include <cstring>        // C 字符串处理
#include <string>         // C++ 字符串类
#include <vector>         // C++ 动态数组
#include <iostream>       // C++ 输入输出流 (用于 getline)

// Windows 平台特定头文件
#ifdef _WIN32
#include <windows.h>      // Windows API (用于设置控制台编码)
#include <io.h>           // Windows I/O (用于 _setmode)
#include <fcntl.h>        // 文件控制 (用于 _O_U16TEXT)
#endif

// ============================================================================
// 辅助函数：设置 Windows 控制台 UTF-8 支持
// ============================================================================
/*
 * Windows 控制台默认使用 GBK 编码，导致中文显示乱码。
 * 这个函数将控制台设置为 UTF-8 模式，确保中文正常显示。
 * 
 * 技术细节：
 * - SetConsoleOutputCP(CP_UTF8): 设置输出代码页为 UTF-8
 * - SetConsoleCP(CP_UTF8): 设置输入代码页为 UTF-8
 * - _setmode: 设置文件描述符的文本模式
 */
static void setup_console_utf8() {
#ifdef _WIN32
    // 设置控制台输入输出代码页为 UTF-8 (65001)
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    // 启用控制台虚拟终端处理（支持 ANSI 转义序列，用于彩色输出）
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
    
    // 设置 stdout 为 UTF-8 模式
    setvbuf(stdout, nullptr, _IOFBF, 1000);
    
    printf("✓ Windows 控制台已设置为 UTF-8 模式\n\n");
#else
    // Linux/macOS 通常默认使用 UTF-8，无需特殊设置
    printf("✓ 控制台编码检查完成\n\n");
#endif
}

// ============================================================================
// 辅助函数：打印使用说明
// ============================================================================
static void print_usage(int argc, char ** argv) {
    printf("\n用法示例：\n");
    printf("\n    %s -m <模型路径> [-c <上下文大小>] [-ngl <GPU层数>]\n", argv[0]);
    printf("\n参数说明：\n");
    printf("    -m    模型文件路径 (必需，例如：model.gguf)\n");
    printf("    -c    上下文大小 (默认：4096，越大支持的对话轮次越多)\n");
    printf("    -ngl  GPU 加速层数 (默认：99，即全部加载到 GPU)\n");
    printf("\n对话模式：\n");
    printf("    程序启动后进入交互式对话模式\n");
    printf("    输入消息后按回车发送\n");
    printf("    输入空行（直接按回车）退出程序\n");
    printf("\n示例：\n");
    printf("    %s -m qwen2-7b-instruct.gguf -c 8192 -ngl 32\n", argv[0]);
    printf("\n");
}

// ============================================================================
// 主函数
// ============================================================================
int main(int argc, char ** argv) {
    // ------------------------------------------------------------------------
    // 1. 设置控制台编码（Windows UTF-8 支持）
    // ------------------------------------------------------------------------
    setup_console_utf8();
    
    // ------------------------------------------------------------------------
    // 2. 参数定义和解析
    // ------------------------------------------------------------------------
    
    std::string model_path;     // 模型文件的路径
    int ngl = 99;               // GPU 层数 (99 表示尽可能多地使用 GPU)
    int n_ctx = 4096;           // 上下文大小（影响可记忆的对话长度）

    // 解析命令行参数
    {
        for (int i = 1; i < argc; i++) {
            if (strcmp(argv[i], "-m") == 0) {
                // 模型路径参数
                if (i + 1 < argc) {
                    model_path = argv[++i];
                } else {
                    print_usage(argc, argv);
                    return 1;
                }
            } else if (strcmp(argv[i], "-c") == 0) {
                // 上下文大小参数
                if (i + 1 < argc) {
                    try {
                        n_ctx = std::stoi(argv[++i]);
                    } catch (...) {
                        fprintf(stderr, "错误：-c 参数必须是整数\n");
                        print_usage(argc, argv);
                        return 1;
                    }
                } else {
                    print_usage(argc, argv);
                    return 1;
                }
            } else if (strcmp(argv[i], "-ngl") == 0) {
                // GPU 层数参数
                if (i + 1 < argc) {
                    try {
                        ngl = std::stoi(argv[++i]);
                    } catch (...) {
                        fprintf(stderr, "错误：-ngl 参数必须是整数\n");
                        print_usage(argc, argv);
                        return 1;
                    }
                } else {
                    print_usage(argc, argv);
                    return 1;
                }
            } else {
                fprintf(stderr, "错误：未知参数 %s\n", argv[i]);
                print_usage(argc, argv);
                return 1;
            }
        }
        
        // 检查模型路径是否提供
        if (model_path.empty()) {
            fprintf(stderr, "错误：必须提供模型路径 (-m 参数)\n");
            print_usage(argc, argv);
            return 1;
        }
    }

    // 打印配置信息
    printf("=== 配置信息 ===\n");
    printf("模型路径: %s\n", model_path.c_str());
    printf("GPU 层数: %d\n", ngl);
    printf("上下文大小: %d tokens\n", n_ctx);
    printf("================\n\n");

    // ------------------------------------------------------------------------
    // 3. 加载后端 (Backend)
    // ------------------------------------------------------------------------
    
    /*
     * llama.cpp 支持多种计算后端：
     * - CPU: 纯 CPU 计算
     * - CUDA: NVIDIA GPU 加速
     * - Metal: Apple GPU 加速
     * - Vulkan: 跨平台 GPU 加速
     * - SYCL: Intel GPU 加速
     * 
     * ggml_backend_load_all() 会自动加载所有可用的后端
     */
    printf("正在加载计算后端...\n");
    ggml_backend_load_all();

    // ------------------------------------------------------------------------
    // 4. 初始化模型 (Model)
    // ------------------------------------------------------------------------
    
    printf("正在加载模型...\n");
    llama_model_params model_params = llama_model_default_params();
    model_params.n_gpu_layers = ngl;  // 设置 GPU 层数

    // 从 GGUF 文件加载模型
    llama_model * model = llama_model_load_from_file(model_path.c_str(), model_params);

    if (model == NULL) {
        fprintf(stderr, "错误：无法加载模型文件 %s\n", model_path.c_str());
        return 1;
    }
    printf("✓ 模型加载成功！\n\n");

    // ------------------------------------------------------------------------
    // 5. 获取词汇表 (Vocabulary)
    // ------------------------------------------------------------------------
    
    /*
     * 词汇表用于：
     * - 将文本转换为 token ID (tokenization)
     * - 将 token ID 转换回文本 (detokenization)
     * - 判断特殊 token (如 EOS, BOS 等)
     */
    const llama_vocab * vocab = llama_model_get_vocab(model);

    // ------------------------------------------------------------------------
    // 6. 初始化上下文 (Context)
    // ------------------------------------------------------------------------
    
    /*
     * 上下文 (Context) 是模型的运行时状态，包含：
     * - KV 缓存：存储之前 token 的键值对，用于加速生成
     * - 计算图：定义前向传播的计算流程
     * - 内存池：管理计算所需的临时内存
     * 
     * 对话模式下的重要参数：
     * - n_ctx: 上下文大小（支持的最大 token 数）
     *   影响：可记忆的对话长度，越大越好但消耗更多内存
     * - n_batch: 批处理大小（一次处理的最大 token 数）
     *   影响：首次处理提示词的速度
     */
    printf("正在初始化上下文...\n");
    
    llama_context_params ctx_params = llama_context_default_params();
    ctx_params.n_ctx = n_ctx;      // 上下文大小
    ctx_params.n_batch = n_ctx;    // 批处理大小设为上下文大小
    ctx_params.no_perf = false;    // 启用性能统计

    llama_context * ctx = llama_init_from_model(model, ctx_params);

    if (ctx == NULL) {
        fprintf(stderr, "错误：无法创建上下文\n");
        llama_model_free(model);
        return 1;
    }
    printf("✓ 上下文初始化成功！\n\n");

    // ------------------------------------------------------------------------
    // 7. 初始化采样器 (Sampler)
    // ------------------------------------------------------------------------
    
    /*
     * 采样器决定如何从模型输出的概率分布中选择下一个 token。
     * 
     * 这里使用的采样策略链：
     * 1. min_p: 最小概率阈值采样
     *    - 过滤掉概率过低的 token
     *    - 参数 0.05f 表示保留概率 >= 5% 的 token
     * 
     * 2. temperature: 温度采样
     *    - 控制输出的随机性
     *    - 0.8f 表示稍微增加随机性（< 1.0 更确定，> 1.0 更随机）
     * 
     * 3. dist: 分布采样
     *    - 从过滤后的概率分布中采样
     *    - 使用固定随机种子保证可复现性
     * 
     * 与 greedy 采样的区别：
     * - greedy: 总是选择概率最高的 token（输出固定）
     * - 当前策略: 根据概率分布随机采样（输出多样化）
     */
    printf("正在初始化采样器...\n");
    
    llama_sampler * smpl = llama_sampler_chain_init(llama_sampler_chain_default_params());
    
    // 添加采样策略链
    llama_sampler_chain_add(smpl, llama_sampler_init_min_p(0.05f, 1));     // min_p 采样
    llama_sampler_chain_add(smpl, llama_sampler_init_temp(0.8f));           // 温度采样
    llama_sampler_chain_add(smpl, llama_sampler_init_dist(LLAMA_DEFAULT_SEED)); // 分布采样
    
    printf("✓ 采样器初始化成功！\n");
    printf("  采样策略: min_p(0.05) + temperature(0.8) + dist\n\n");

    // ------------------------------------------------------------------------
    // 8. 获取聊天模板 (Chat Template) ⭐ 核心新增
    // ------------------------------------------------------------------------
    
    /*
     * 聊天模板 (Chat Template) 是什么？
     * ====================================
     * 
     * 不同的语言模型需要不同的对话格式才能正确理解指令。
     * 例如：
     * 
     * Qwen2 格式：
     * <|im_start|>system
     * You are a helpful assistant.<|im_end|>
     * <|im_start|>user
     * 你好<|im_end|>
     * <|im_start|>assistant
     * 
     * Llama3 格式：
     * <|begin_of_text|><|start_header_id|>user<|end_header_id|>
     * 你好<|eot_id|><|start_header_id|>assistant<|end_header_id|>
     * 
     * ChatML 格式：
     * <|im_start|>user
     * 你好<|im_end|>
     * <|im_start|>assistant
     * 
     * 聊天模板的作用：
     * 1. 自动将对话消息格式化为模型期望的格式
     * 2. 处理系统提示、用户输入、助手回复
     * 3. 添加必要的特殊 token
     * 
     * llama_model_chat_template() 会读取模型文件中内置的模板
     * 大多数 GGUF 模型都包含正确的聊天模板
     */
    const char * chat_template = llama_model_chat_template(model, nullptr);
    
    if (chat_template == nullptr) {
        fprintf(stderr, "警告：模型未包含聊天模板，将使用默认格式\n");
        fprintf(stderr, "      生成效果可能不如预期\n\n");
    } else {
        printf("✓ 检测到模型聊天模板\n\n");
    }

    // ------------------------------------------------------------------------
    // 9. 消息历史管理 ⭐ 新增
    // ------------------------------------------------------------------------
    
    /*
     * 消息历史 (Message History) 的作用：
     * =====================================
     * 
     * 在多轮对话中，需要保存所有历史消息，包括：
     * - 用户的问题
     * - 助手的回答
     * 
     * llama_chat_message 结构体包含：
     * - role: 角色（"system" / "user" / "assistant"）
     * - content: 消息内容（文本）
     * 
     * 每次新的对话轮次：
     * 1. 添加用户消息到历史
     * 2. 应用聊天模板格式化所有历史消息
     * 3. 只发送新增的部分给模型（优化性能）
     * 4. 生成回复后添加到历史
     */
    std::vector<llama_chat_message> messages;  // 消息历史列表
    
    // 可选：添加系统提示（定义助手的行为）
    // 注释掉这部分，让模型使用默认行为
    // messages.push_back({"system", "你是一个乐于助人的AI助手。"});

    // ------------------------------------------------------------------------
    // 10. 对话循环 ⭐ 核心新增
    // ------------------------------------------------------------------------
    
    /*
     * 交互式对话循环的流程：
     * ======================
     * 
     * 1. 读取用户输入
     * 2. 如果输入为空，退出循环
     * 3. 将用户消息添加到历史
     * 4. 应用聊天模板格式化消息
     * 5. 分词并生成回复
     * 6. 将助手回复添加到历史
     * 7. 返回步骤 1
     * 
     * KV 缓存复用优化：
     * - prev_len: 记录上一轮已处理的消息长度
     * - 每次只处理新增的部分，避免重复计算
     * - 大幅提升多轮对话的速度
     */
    
    printf("================================================\n");
    printf("  交互式对话模式\n");
    printf("================================================\n");
    printf("输入消息后按回车发送\n");
    printf("输入空行（直接按回车）退出程序\n");
    printf("================================================\n\n");

    // 用于存储格式化后的提示词
    std::vector<char> formatted;
    formatted.resize(n_ctx);  // 预分配空间
    
    int prev_len = 0;  // 记录上一轮已处理的长度（用于 KV 缓存复用）

    while (true) {
        // ====================================================================
        // 10.1 获取用户输入
        // ====================================================================
        
        printf("\033[32m用户> \033[0m");  // 绿色提示符
        fflush(stdout);
        
        std::string user_input;
        std::getline(std::cin, user_input);
        
        // 检查是否退出
        if (user_input.empty()) {
            printf("\n再见！👋\n");
            break;
        }

        // ====================================================================
        // 10.2 添加用户消息到历史
        // ====================================================================
        
        /*
         * 需要使用 strdup() 复制字符串，因为：
         * - llama_chat_message 需要 const char* 指针
         * - user_input 是临时变量，循环后会被销毁
         * - strdup() 在堆上分配内存，需要在最后手动释放
         */
        messages.push_back({"user", strdup(user_input.c_str())});

        // ====================================================================
        // 10.3 应用聊天模板格式化消息 ⭐ 关键步骤
        // ====================================================================
        
        /*
         * llama_chat_apply_template() 的作用：
         * =====================================
         * 
         * 将消息列表转换为模型期望的格式化文本。
         * 
         * 参数说明：
         * - tmpl: 聊天模板字符串
         * - messages.data(): 消息数组指针
         * - messages.size(): 消息数量
         * - true: add_assistant_prompt，添加助手提示符
         *   例如：<|im_start|>assistant\n
         *   表示接下来应该是助手的回复
         * - formatted.data(): 输出缓冲区
         * - formatted.size(): 缓冲区大小
         * 
         * 返回值：
         * - > 0: 格式化后的文本长度
         * - < 0: 出错（通常是缓冲区太小）
         * 
         * 第一次调用可能返回负数（缓冲区太小），此时：
         * 1. 扩大 formatted 缓冲区
         * 2. 重新调用
         */
        int new_len = llama_chat_apply_template(
            chat_template,
            messages.data(),
            messages.size(),
            true,  // 添加助手提示符
            formatted.data(),
            formatted.size()
        );
        
        // 如果缓冲区不够大，扩大并重试
        if (new_len > (int)formatted.size()) {
            formatted.resize(new_len);
            new_len = llama_chat_apply_template(
                chat_template,
                messages.data(),
                messages.size(),
                true,
                formatted.data(),
                formatted.size()
            );
        }
        
        if (new_len < 0) {
            fprintf(stderr, "错误：应用聊天模板失败\n");
            break;
        }

        // ====================================================================
        // 10.4 KV 缓存复用优化 ⭐ 性能关键
        // ====================================================================
        
        /*
         * 为什么需要 KV 缓存复用？
         * ========================
         * 
         * 假设三轮对话：
         * 轮次 1: [用户问题1] -> [助手回答1]
         * 轮次 2: [用户问题1] [助手回答1] [用户问题2] -> [助手回答2]
         * 轮次 3: [用户问题1] [助手回答1] [用户问题2] [助手回答2] [用户问题3] -> [助手回答3]
         * 
         * 朴素方法：每次都重新处理所有历史消息
         * - 轮次 2 重复计算轮次 1 的内容
         * - 轮次 3 重复计算轮次 1 和 2 的内容
         * - 非常浪费计算资源！
         * 
         * KV 缓存复用：
         * - prev_len 记录上一轮已处理的长度
         * - 本轮只处理从 prev_len 到 new_len 的新增部分
         * - 之前的 KV 缓存保留在上下文中，无需重新计算
         * - 速度提升可达 10-100 倍！
         * 
         * 实现方式：
         * - formatted[prev_len, new_len) 是本轮新增的文本
         * - 只对这部分进行分词和解码
         */
        std::string prompt(formatted.begin() + prev_len, formatted.begin() + new_len);
        
        // 调试信息：打印本轮要处理的提示词（可选）
        // printf("\n[调试] 本轮提示词: %s\n", prompt.c_str());

        // ====================================================================
        // 10.5 分词 (Tokenization)
        // ====================================================================
        
        /*
         * 分词过程：
         * 1. 先调用一次获取 token 数量（传入 NULL 作为输出缓冲区）
         * 2. 分配足够的空间
         * 3. 再次调用进行实际分词
         * 
         * 参数说明（重要）：
         * - add_special: 是否添加特殊 token
         *   第一轮对话设为 true（添加 BOS token）
         *   后续轮次设为 false（复用之前的 BOS）
         * - parse_special: 是否解析特殊 token
         *   始终设为 true
         */
        const bool is_first_turn = (messages.size() == 1);  // 判断是否第一轮
        
        const int n_prompt_tokens = -llama_tokenize(
            vocab,
            prompt.c_str(),
            prompt.size(),
            NULL,
            0,
            is_first_turn,  // 只在第一轮添加 BOS token
            true
        );
        
        std::vector<llama_token> prompt_tokens(n_prompt_tokens);
        if (llama_tokenize(
                vocab,
                prompt.c_str(),
                prompt.size(),
                prompt_tokens.data(),
                prompt_tokens.size(),
                is_first_turn,
                true
            ) < 0) {
            fprintf(stderr, "错误：分词失败\n");
            break;
        }

        // ====================================================================
        // 10.6 准备批处理并解码
        // ====================================================================
        
        llama_batch batch = llama_batch_get_one(prompt_tokens.data(), prompt_tokens.size());
        
        // 解码提示词
        if (llama_decode(ctx, batch)) {
            fprintf(stderr, "错误：解码失败\n");
            break;
        }

        // ====================================================================
        // 10.7 生成助手回复 ⭐ 自回归生成
        // ====================================================================
        
        printf("\033[33m助手> \033[0m");  // 黄色提示符
        fflush(stdout);
        
        std::string assistant_response;  // 保存助手的完整回复
        llama_token new_token_id;

        // 自回归生成循环
        while (true) {
            // ================================================================
            // 10.7.1 采样下一个 token
            // ================================================================
            
            /*
             * llama_sampler_sample() 根据采样策略选择下一个 token
             * 参数：
             * - smpl: 采样器（之前初始化的采样链）
             * - ctx: 上下文（包含模型输出的 logits）
             * - -1: 使用最后一个位置的 logits
             */
            new_token_id = llama_sampler_sample(smpl, ctx, -1);

            // ================================================================
            // 10.7.2 检查是否结束生成
            // ================================================================
            
            /*
             * EOG (End Of Generation) token 表示生成结束，包括：
             * - EOS (End Of Sequence): 序列结束
             * - EOT (End Of Turn): 对话轮次结束
             * - 其他模型特定的结束 token
             * 
             * 检测到结束 token 时，跳出生成循环
             */
            if (llama_vocab_is_eog(vocab, new_token_id)) {
                break;
            }

            // ================================================================
            // 10.7.3 将 token 转换为文本并输出
            // ================================================================
            
            char buf[256];
            int n = llama_token_to_piece(vocab, new_token_id, buf, sizeof(buf), 0, true);
            if (n < 0) {
                fprintf(stderr, "\n错误：token 转换失败\n");
                break;
            }
            
            std::string piece(buf, n);
            printf("%s", piece.c_str());
            fflush(stdout);  // 立即刷新输出，实现流式显示效果
            
            // 保存到完整回复中
            assistant_response += piece;

            // ================================================================
            // 10.7.4 检查上下文是否已满
            // ================================================================
            
            /*
             * llama_memory_seq_pos_max() 返回当前使用的上下文位置
             * 如果超过 n_ctx，需要：
             * - 清理旧的 KV 缓存
             * - 或者提示用户开始新对话
             * 
             * 这里采用简单策略：提示用户重启程序
             */
            int n_ctx_used = llama_memory_seq_pos_max(llama_get_memory(ctx), 0) + 1;
            if (n_ctx_used >= n_ctx) {
                printf("\n\n警告：上下文已满，请重启程序开始新对话\n");
                break;
            }

            // ================================================================
            // 10.7.5 准备下一次迭代
            // ================================================================
            
            /*
             * 将新生成的 token 作为下一次解码的输入
             * 这就是"自回归"的含义：使用自己的输出作为输入
             */
            batch = llama_batch_get_one(&new_token_id, 1);
            
            // 解码新 token
            if (llama_decode(ctx, batch)) {
                fprintf(stderr, "\n错误：解码失败\n");
                break;
            }
        }
        
        printf("\n\n");  // 换行，准备下一轮对话

        // ====================================================================
        // 10.8 添加助手回复到历史
        // ====================================================================
        
        messages.push_back({"assistant", strdup(assistant_response.c_str())});

        // ====================================================================
        // 10.9 更新 prev_len（为下一轮做准备）
        // ====================================================================
        
        /*
         * 计算当前所有消息格式化后的总长度
         * 下一轮只需要处理超过这个长度的部分
         * 
         * 注意：add_assistant_prompt 设为 false
         * 因为这次不需要添加助手提示符，只计算已有内容的长度
         */
        prev_len = llama_chat_apply_template(
            chat_template,
            messages.data(),
            messages.size(),
            false,  // 不添加助手提示符
            nullptr,
            0
        );
        
        if (prev_len < 0) {
            fprintf(stderr, "错误：更新 prev_len 失败\n");
            break;
        }
    }

    // ------------------------------------------------------------------------
    // 11. 性能统计
    // ------------------------------------------------------------------------
    
    printf("\n=== 性能统计 ===\n");
    llama_perf_sampler_print(smpl);
    llama_perf_context_print(ctx);
    printf("\n");

    // ------------------------------------------------------------------------
    // 12. 清理资源
    // ------------------------------------------------------------------------
    
    /*
     * 重要：必须按照正确的顺序释放资源！
     * 1. 释放消息历史中的字符串内存
     * 2. 释放采样器
     * 3. 释放上下文
     * 4. 释放模型
     * 
     * 顺序错误可能导致内存泄漏或崩溃
     */
    printf("正在清理资源...\n");
    
    // 释放消息内容
    for (auto & msg : messages) {
        free(const_cast<char *>(msg.content));
    }
    
    llama_sampler_free(smpl);
    llama_free(ctx);
    llama_model_free(model);
    
    printf("✓ 资源清理完成！\n");

    return 0;
}

/*
 * ============================================================================
 * 学习总结：从单次推理到对话系统
 * ============================================================================
 * 
 * 1. 关键新增功能对比：
 * 
 *    单次推理版本 → 对话系统版本
 *    ----------------------------------------
 *    ✓ 命令行提示词 → 交互式输入循环
 *    ✓ 直接分词     → 聊天模板格式化
 *    ✓ 单次生成     → 多轮对话
 *    ✓ 完整重算     → KV 缓存复用
 *    ✓ 英文输出     → UTF-8 中文支持
 * 
 * 2. 聊天模板的重要性：
 * 
 *    没有聊天模板：
 *    输入 "你好" → 直接分词 → 模型不理解（输出奇怪）
 *    
 *    使用聊天模板：
 *    输入 "你好" → 格式化为 "<|im_start|>user\n你好<|im_end|>..."
 *                → 模型正确理解 → 正常回复
 * 
 * 3. KV 缓存复用的性能提升：
 * 
 *    不复用（每次重算所有历史）：
 *    轮次 1: 处理 10 tokens  (耗时 1s)
 *    轮次 2: 处理 50 tokens  (耗时 5s) ← 重复计算轮次 1
 *    轮次 3: 处理 100 tokens (耗时 10s) ← 重复计算轮次 1+2
 *    
 *    使用缓存复用：
 *    轮次 1: 处理 10 tokens  (耗时 1s)
 *    轮次 2: 处理 40 tokens  (耗时 4s) ← 只处理新增部分
 *    轮次 3: 处理 50 tokens  (耗时 5s) ← 只处理新增部分
 * 
 * 4. 消息历史管理：
 * 
 *    - 使用 std::vector<llama_chat_message> 存储对话
 *    - 每条消息包含 role 和 content
 *    - 通过聊天模板将历史格式化为提示词
 *    - 只发送新增部分给模型（配合 KV 缓存）
 * 
 * 5. 关键技术要点：
 * 
 *    a) Windows UTF-8 支持：
 *       - SetConsoleOutputCP(CP_UTF8)
 *       - 解决中文乱码问题
 *    
 *    b) 聊天模板应用：
 *       - llama_chat_apply_template()
 *       - 自动格式化消息为模型格式
 *    
 *    c) KV 缓存复用：
 *       - prev_len 记录已处理长度
 *       - 只处理新增部分
 *    
 *    d) 采样策略：
 *       - min_p + temperature + dist
 *       - 比 greedy 更自然
 * 
 * 6. 进阶扩展方向：
 * 
 *    - 流式输出到文件
 *    - 支持系统提示词定制
 *    - 实现上下文窗口滑动（自动清理旧消息）
 *    - 添加停止词检测
 *    - 支持多模态输入（图片、语音）
 *    - 实现思维链 (Chain-of-Thought)
 * 
 * 7. 常见问题排查：
 * 
 *    Q: 中文乱码？
 *    A: 确保调用了 setup_console_utf8()
 *    
 *    Q: 输出内容不对？
 *    A: 检查模型是否包含聊天模板
 *       使用 llama_model_chat_template() 验证
 *    
 *    Q: 多轮对话很慢？
 *    A: 检查是否正确实现了 KV 缓存复用
 *       确认 prev_len 正确更新
 *    
 *    Q: 上下文不足？
 *    A: 增大 -c 参数（如 -c 8192）
 *       或实现滑动窗口清理旧消息
 * 
 * ============================================================================
 */
