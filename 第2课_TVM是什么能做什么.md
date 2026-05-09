# 第 2 课 · TVM 是什么，能做什么

> 学习时间：1-2 小时
> 前置要求：第 1 课（理解编译器的基本概念）

---

## 一、为什么深度学习需要专门的编译器？

### 1.1 先看一个数字

2012 年，AlexNet 拿了 ImageNet 冠军。这个模型有 6000 万个参数，需要约 7.2 亿次浮点运算做一次推理。

2023 年，GPT-4 的参数规模估计在 1.8 万亿。一次推理的计算量是 AlexNet 的 **上千万倍**。

**硬件的算力增长跟不上模型的计算需求增长。** 这就是为什么我们需要编译器——把每一点算力都榨干。

### 1.2 为什么不能直接用 GCC/LLVM？

你已经知道，GCC 可以把 C 代码编译成高效的机器码。那为什么不能把神经网络"翻译成 C 代码"然后用 GCC 编译？

**理论上可以，但实际上效果很差。** 原因有三：

**原因一：神经网络的计算模式和普通程序不同。**

普通程序是"控制密集"的——大量 `if/else`、函数调用、指针跳转。神经网络是"计算密集"的——99% 的时间都在做一个操作：**矩阵乘法**。

GCC 的优化是为前者设计的，对于"一个巨大嵌套循环里面全是浮点乘加"这种模式，它不知道该做什么特别的优化。

**原因二：硬件太多，手写不现实。**

你的模型可能要跑在：
- 服务器的 Intel/AMD CPU 上
- NVIDIA GPU（CUDA 架构）
- 手机的 ARM CPU + GPU
- 嵌入式设备的 Cortex-M 微控制器
- 各种 AI 加速芯片（NPU、TPU）

为每种硬件手写一个算子实现？`Conv2D` 在 6 种硬件上各写 5 种优化变体 = 30 份代码。而且每种硬件的"快"的写法完全不同——CPU 上快的代码在 GPU 上可能慢得离谱。

**原因三：模型的 graph 结构本身有优化空间。**

一个神经网络不是一个孤立的矩阵乘法，而是几百个算子的**有向图**（DAG）。相邻的算子可以融合成一个 kernel，减少内存读写；推理时 batch normalization 的权重可以提前折叠进卷积核；输入形状确定后有些分支根本不会走到……

这些是**图级别的优化**，传统编译器完全不懂"Conv2D + BatchNorm + ReLU 可以合并"这种事。

### 1.3 AI 编译器要解决的核心问题

一句话概括：

> **给定一个神经网络模型和一个目标硬件，自动生成最优的执行代码。**

这里的"最优"包括：最快、最省内存、最省电。

---

## 二、TVM 的整体架构

TVM 的架构分为四个大层：

```
┌──────────────────────────────────────────────┐
│  前端 (Frontend)                              │
│  PyTorch → ONNX → Relay/Relax IR             │
│  TensorFlow → TFLite → ...                   │
├──────────────────────────────────────────────┤
│  图级优化 (Graph Optimization)                │
│  算子融合、常量折叠、内存规划、类型推导        │
├──────────────────────────────────────────────┤
│  张量级优化 (Tensor-level Optimization)       │
│  TE (Tensor Expression) + Schedule            │
│  AutoTVM / AutoScheduler 自动调优             │
│  生成 TIR (Tensor IR)                        │
├──────────────────────────────────────────────┤
│  后端代码生成 (Code Generation)               │
│  LLVM (CPU) / CUDA (NVIDIA) / Vulkan / ...   │
└──────────────────────────────────────────────┘
```

### 2.1 前端（Frontend）—— 把各种模型接进来

TVM 支持从几乎所有主流框架导入模型：

| 框架 | TVM 前端模块 | 原理 |
|------|-------------|------|
| PyTorch | `relay.frontend.from_pytorch` | 读取 TorchScript 计算图 |
| TensorFlow | `relay.frontend.from_tensorflow` | 读取 TF 的 GraphDef |
| ONNX | `relay.frontend.from_onnx` | 读取 ONNX 通用格式 |
| Keras | `relay.frontend.from_keras` | 读取 Keras H5 模型 |
| TFLite | `relay.frontend.from_tflite` | 读取 TFLite FlatBuffer |
| CoreML | `relay.frontend.from_coreml` | 读取 Apple CoreML 格式 |

不管原始模型是什么，前端的工作都是**把它翻译成 Relay IR**——TVM 的统一中间表示。

### 2.2 图级优化（Graph Optimization）

拿到 Relay IR 之后，TVM 对整张计算图做优化。最重要的优化是**算子融合（Operator Fusion）**：

```
融合前：                      融合后：
  Conv2D                       ┌─────────────┐
    ↓                          │  fused_op   │
  BatchNorm  ───→              │  (一次性完成 │
    ↓                          │   三层计算)  │
  ReLU                         └─────────────┘
```

融合的好处：三个操作在一个 kernel 里完成，中间结果不需要写回主存再读出来。**内存访问往往是 AI 计算的瓶颈，不是计算本身。**

其他图级优化包括：
- **常量折叠**：模型里训练时定死的权重，编译时就算出结果
- **死代码消除**：去掉永远不会被调用的分支
- **内存规划**：分配最小需要的内存，尽量复用中间 buffer
- **layout 转换**：把数据布局（NCHW → NHWC）转换成目标硬件偏好的形式

### 2.3 张量级优化（Tensor-level Optimization）

图级优化结束后，每个算子（如 Conv2D）还需要被翻译成具体的循环代码。这就是 TE 和 TIR 的工作。

**TE (Tensor Expression)**：用 Python 描述一个算子的计算逻辑。比如向量加法：

```python
import tvm.te as te

n = te.var("n")
A = te.placeholder((n,), name="A")
B = te.placeholder((n,), name="B")
C = te.compute((n,), lambda i: A[i] + B[i], name="C")
```

这段代码只描述了**算什么**（compute），没有描述**怎么算**（schedule）。

**Schedule**：同一段计算逻辑，可以有不同的执行方式：

```python
s = te.create_schedule(C.op)

# 方式1：单线程顺序执行
# for (int i = 0; i < n; i++) C[i] = A[i] + B[i];

# 方式2：把循环切开，外层并行执行
outer, inner = s[C].split(C.op.axis[0], factor=64)
s[C].parallel(outer)
s[C].vectorize(inner)
```

同样一个加法，Schedule 不同，在不同的硬件上性能可能差 10 倍以上。

**TIR (Tensor IR)**：TE + Schedule 生成的低层中间表示，长这样（伪代码）：

```
for i.outer in range(0, n, 64):      // 并行，分给不同 CPU 核
  for i.inner in range(0, 64):        // 向量化，SIMD 指令
    C[i.outer*64 + i.inner] = A[...] + B[...]
```

TIR 已经非常接近最终代码了——它和 LLVM IR 之间存在直接的映射关系。

### 2.4 后端代码生成（Code Generation）

最后一步，把 TIR（或更低层的 IR）翻译成目标硬件的代码：

```
TIR → LLVM IR → x86/ARM 机器码     （CPU）
TIR → CUDA C → PTX → GPU 机器码    （NVIDIA GPU）
TIR → OpenCL C → GPU 机器码        （其他 GPU）
TIR → C 源码 → 嵌入式编译器        （单片机）
```

每个后端都是一个独立的 codegen 模块，继承自同一个基类，实现了"把 IR 翻译成目标语言"的接口。

---

## 三、TVM 的四大核心组件

从"代码怎么写"的角度来看，TVM 可以分解为四个组件：

### 3.1 IR（中间表示）—— 数据的"形状"

IR 定义了编译器内部如何表示信息。TVM 有两层 IR：

| IR | 抽象层级 | 类比 |
|----|---------|------|
| **Relay IR**（图级） | 整张神经网络计算图 | C 语言的函数调用图 |
| **TIR**（张量级） | 单个算子的循环计算 | 展开后的嵌套 for 循环 |

此外还有 Relax——Relay 的演进版本，支持动态形状和控制流。

### 3.2 Pass（优化遍）—— 对 IR 的"变换"

Pass 就是对 IR 做某种变换。每个 pass 做一件事，多个 pass 串成管线：

```
Relay IR → [类型推导] → [常量折叠] → [算子融合] → [内存规划] → 优化后的 Relay IR
```

继续：

```
优化后的 Relay IR → [Lowering] → TIR → [循环分块] → [向量化] → [展开] → 优化后的 TIR
```

**类比**：就像 C 编译器中的多轮优化（O1, O2, O3），每一轮跑多个优化 pass。

### 3.3 Codegen（代码生成）—— 把 IR 变成真代码

负责把 TVM 内部的 IR 翻译成目标设备能跑的东西。不同的 codegen 共享同一个框架，但输出完全不同的代码。

### 3.4 Runtime（运行时）—— 在目标设备上执行

编译好的模型需要一个"最小的运行环境"来加载和执行。TVM 的 runtime 是纯 C/C++ 写的，可以编译成非常小的库（几十到几百 KB），适合嵌入到手机 App 或嵌入式固件中。

运行时负责：
- 加载编译好的模型文件
- 管理内存（分配/释放张量）
- 调用编译好的 kernel 函数
- 管理异构设备间的数据传输

**Runtime 是你作为 C 程序员最熟悉的部分**——后面会花整个第 4 单元来精读它。

---

## 四、一个完整案例：从 PyTorch 到手机

让我们从一个具体例子来看 TVM 的全流程：

```python
import tvm
from tvm import relay
import torch
import torchvision

# 1. 拿一个训练好的 PyTorch 模型
model = torchvision.models.resnet18(pretrained=True)
model.eval()

# 2. 导出为 TorchScript，转成 Relay IR
input_shape = [1, 3, 224, 224]
scripted_model = torch.jit.trace(model, torch.randn(input_shape))
mod, params = relay.frontend.from_pytorch(scripted_model, [("input", input_shape)])

# 3. 编译：选目标硬件，优化，生成代码
target = "llvm -mcpu=skylake"  # 目标：Intel Skylake CPU
with tvm.transform.PassContext(opt_level=3):
    lib = relay.build(mod, target=target, params=params)

# 4. 保存编译好的模块
lib.export_library("resnet18.so")

# 5. 在目标设备上加载并推理
# （这个代码可以跑在没有 Python 的手机上）
import tvm.runtime as rt
loaded = rt.load_module("resnet18.so")
# ... 输入数据，运行推理 ...
```

整个过程就是一次**编译**：输入是 PyTorch 模型，输出是一个优化过的 `.so` 文件。

---

## 五、TVM 和传统编译器的对应关系

回顾第 1 课学的编译器五阶段，把它们和 TVM 对应起来：

| 传统编译器 | TVM |
|-----------|-----|
| 词法分析 / 语法分析 | Frontend 导入（解析模型格式） |
| AST | Relay IR（图级中间表示） |
| 中间代码（三地址码） | TIR（张量级中间表示） |
| 优化 | Relay Pass（图优化）+ TIR Pass（循环优化） |
| 代码生成 | Codegen（LLVM/CUDA/Vulkan...） |
| 可执行文件加载 | Runtime |

你看，结构完全一样。**AI 编译器就是编译器**，只是输入和优化手段不同。

---

## 六、本课练习

### 练习 1：画出 TVM 的数据流（必做）

在纸上画出 TVM 的完整数据流：

```
PyTorch 模型 → (  ) → (  ) → (  ) → (  ) → 手机可执行文件
```

在括号里填入正确的阶段名称。然后在每个阶段旁边标注：这个过程输入的数据形式是什么，输出的数据形式是什么。

### 练习 2：理解算子融合（必做）

以下三个算子经常一起出现：
```
Conv2D → BatchNorm → ReLU
```

- Conv2D：做卷积，大量乘加运算
- BatchNorm：对每个通道做"减均值除以标准差"的归一化
- ReLU：把负数变成 0

如果不融合，中间结果（Conv2D 的输出、BatchNorm 的输出）都需要写回内存再读出来。如果融合，数据可以在寄存器/缓存中就完成三层计算。

在纸上画出融合前和融合后的数据流动图，标注每次内存读写的发生位置。用箭头粗细或颜色深浅表达"内存流量"——融合后流量应该少很多。

### 练习 3：浏览 TVM 官网和 README

1. 打开 [TVM 官网 Overview 页面](https://tvm.apache.org/docs/arch/index.html)
2. 找到 "Architecture" 或 "Overview" 相关章节
3. 对照本课讲的四层架构，看看官网是怎么画架构图的
4. 在 TVM 源码根目录打开 `README.md`，浏览一遍（不要求全部看懂，但要知道有哪些大块内容）

---

## 七、本课要点回顾

1. AI 需要专门编译器，因为它的计算模式、硬件多样性、图级优化需求都和传统程序不同
2. TVM 的四层架构：Frontend → 图优化 → TE/TIR → Codegen
3. 四大组件：IR（表示数据）、Pass（变换数据）、Codegen（翻译数据）、Runtime（执行数据）
4. TVM 和传统编译器本质相同，只是"输入是神经网络"而非"源代码"
5. 编译的目标：自动为任意模型在任意硬件上生成最优代码

---

## 八、阅读材料

- [TVM 官方架构文档](https://tvm.apache.org/docs/arch/index.html)
- TVM 源码根目录的 `README.md`
- [TVM: An Automated End-to-End Optimizing Compiler for Deep Learning (原始论文)](https://arxiv.org/abs/1902.04799) —— 不用全读，读 Introduction 感受一下就好

---

*下一课预告：理论和概念讲到这，下节课我们来真的——从源码编译 TVM，你会在自己的机器上跑通第一个 TVM 程序。*
