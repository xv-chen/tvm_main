# Apache TVM 学习路线（C 语言背景）

## 项目概述

Apache TVM 是一个开源的机器学习编译器框架。它做的事情：**把 PyTorch/TensorFlow 训练的 AI 模型，编译成能在各种设备（手机、嵌入式、GPU）上高效运行的代码。**

类比：就像 GCC 把 C 代码编译成 x86 汇编，TVM 把神经网络"编译"成 ARM/GPU 机器码。

---

## 现状和差距分析

| 技能 | 现状 | 需要达到 |
|------|------|----------|
| C 语言 | 会 | 已经有用，TVM 的 runtime 层大量用 C |
| C++ | 不会 | TVM 核心（`src/`）是 C++ |
| Python | 不会 | TVM 的前端接口和编译器 pass 是 Python |
| 编译原理 | 不会 | 需要了解 IR、pass、codegen 等概念 |
| 机器学习基础 | 不会 | 需要知道什么是神经网络、算子 |

---

## 第一阶段：打基础（2-3 个月）

### 1. 学 Python（优先级最高）

TVM 是 **Python-first** 的项目。`python/tvm/` 目录下的所有用户接口、编译器优化 pass 都是 Python 写的。不学 Python 寸步难行。

- 学到能看懂 `class`、`decorator`、`with` 语句、`lambda` 即可
- 重点：理解 Python 如何调用 C++ 代码（TVM 用 FFI 机制）

### 2. 学 C++ 基础

`src/` 和 `include/tvm/` 全是 C++。你会 C 语言，C++ 的语法不是从零开始。

- 重点学：class、模板（template）、智能指针（`shared_ptr`）、STL 容器（`vector`、`map`、`unordered_map`）
- 不需要学很深，能读懂 C++ 代码即可

### 3. 了解编译器的基本概念

- 什么是 IR（中间表示）—— TVM 的核心是 Relay IR 和 TIR
- 什么是 pass（优化遍）
- 什么是 codegen（代码生成）
- 推荐看 [TVM 官方教程的 Introduction 部分](https://tvm.apache.org/docs/tutorial/introduction.html)

---

## 第二阶段：从 Runtime 切入（1-2 个月）

**这是最适合 C 程序员的切入点！** TVM 的 runtime（`src/runtime/`）大量是 C 风格的代码，负责在目标设备上实际执行编译后的模型。

建议按这个顺序阅读源码：

```
src/runtime/
├── c_runtime_api.cc      ← 最接近 C 的 API 入口，从这个文件开始
├── module.cc             ← 运行时模块加载
├── ndarray.cc            ← 张量（数组）在运行时的表示
├── packed_func.cc        ← TVM 的核心抽象：打包函数
└── memory/               ← 内存管理
```

阅读时配合 `include/tvm/runtime/` 的头文件一起看——头文件声明、源文件实现的模式和你熟悉的 C 一样。

---

## 第三阶段：理解核心 IR（2-3 个月）

TVM 有两层 IR：

| IR | 作用 | 代码位置 |
|-----|------|----------|
| **Relay IR** | 高层图 IR，表示整个神经网络的计算图 | `include/tvm/relay/`、`src/relax/` |
| **TIR (Tensor IR)** | 低层 IR，接近循环嵌套的表示 | `include/tvm/tir/`、`src/tir/` |

### 建议先攻 TIR

因为它更接近机器模型，作为 C 程序员更容易理解——TIR 本质上就是嵌套的 for 循环 + 缓冲区访问。

关键文件：
- `include/tvm/tir/stmt.h` —— TIR 的语句定义（`For`、`BufferStore`、`BufferLoad` 等）
- `include/tvm/tir/expr.h` —— TIR 的表达式定义
- `src/tir/transforms/` —— 对 TIR 做优化的各种 pass

---

## 第四阶段：跟着教程动手（持续进行）

TVM 官方教程：

1. **[Getting Started](https://tvm.apache.org/docs/tutorial/index.html)** — 用 Python 调用 TVM 编译一个简单模型
2. **[Tensor Expression](https://tvm.apache.org/docs/tutorial/tensor_expr_get_started.html)** — 手写算子并调优
3. **[TE Schedule 原语](https://tvm.apache.org/docs/tutorial/te_schedule_primitives.html)** — 理解调度空间

动手跑通这些教程，你会有直观的感受。

---

## 第五阶段：深入特定方向

根据兴趣选择：

- **算子优化**：`src/te/`、`python/tvm/te/` —— 和硬件打交道的性能优化
- **代码生成**：`src/target/` —— 生成 CUDA/LLVM/Metal 代码
- **图优化**：`src/relax/` —— Relay/Relax 的图级别优化
- **运行时**：`src/runtime/` —— 你最熟悉的领域

---

## 立刻可以做的 3 件事

1. **今天就装好 TVM**。跟着[官方编译指南](https://tvm.apache.org/docs/install/from_source.html)，用 cmake 把 TVM 编译出来。你能看懂项目根目录下的 `CMakeLists.txt`，作为 C 程序员这应该不难。

2. **跑通第一个 tutorial**。用 Python 调 TVM 做一个 2x2 矩阵加法，看看整个编译流程长什么样。

3. **从 `src/runtime/c_runtime_api.cc` 开始读源码**。这个文件定义的是纯 C 接口（`TVM_DLL` 导出的函数），对你来说障碍最小。

---

## 核心心态

TVM 是一个 **18 万行+** 代码的大型项目，不要试图一下子全理解。把它当成一座城市：

- 你是 C 程序员 → **runtime 层是你的"唐人街"**，从这里落脚
- 逐渐扩展到 C++ 核心 → **IR 数据结构**
- 最后用 Python 串联一切 → **编译器的前端和优化管线**

每理解一个模块就在心里画一张图：这个模块的输入是什么，输出是什么，它做了什么变换。编译器项目最核心的心智模型就是 **"数据在不同阶段被逐步 lowering（降低抽象层次）"**，这跟 C 编译成汇编是同一个道理。
