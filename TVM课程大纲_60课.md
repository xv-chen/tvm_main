# Apache TVM 课程大纲（60 课）

> 适用对象：只会 C 语言的计算机初学者
> 每课约 1-2 小时，建议每周完成 2-3 课，总周期约 6-7 个月

---

## 第 0 单元：起航——搭建环境与建立心智模型（第 1-3 课）

### 第 1 课 · 什么是编译器
- **内容**：从 C 编译器讲起。源代码 → 词法分析 → 语法分析 → 中间表示(IR) → 优化 → 代码生成 → 机器码。把 AI 编译器映射到这个流程上。
- **练习**：手写一个表达式 `a * b + c` 的"编译过程"，画出每一步的中间形式。

### 第 2 课 · TVM 是什么，能做什么
- **内容**：为什么深度学习需要专门的编译器？TVM 的整体架构：前端(Relay/Relax) → 图优化 → TE/TIR → 后端代码生成。四大组件：IR、Pass、Codegen、Runtime。
- **阅读**：`README.md`、官网 Overview 页面。

### 第 3 课 · 从源码编译 TVM
- **内容**：用 cmake 编译 TVM。理解 `CMakeLists.txt` 的顶层结构，配置 `config.cmake`，`make -j` 编译。验证安装成功。
- **阅读**：`CMakeLists.txt`（前 100 行）。
- **练习**：成功编译 TVM，运行 `import tvm` 不报错。

---

## 第 1 单元：Python 速通——刚好够用（第 4-10 课）

### 第 4 课 · 变量、类型、函数
- **内容**：Python 的变量（无类型声明）、基本类型（int, float, str, bool）、函数定义（`def`）、缩进即代码块。对比 C 语言的差异。
- **练习**：用 Python 写一个"判断素数"的函数，体会和 C 的不同。

### 第 5 课 · 列表、元组、字典、集合
- **内容**：`list`、`tuple`、`dict`、`set` 四种容器的创建和操作。列表推导式。
- **练习**：用列表推导式生成前 20 个斐波那契数。

### 第 6 课 · 类与对象
- **内容**：`class` 的定义、`__init__`、`self`、方法、继承。Python 的"一切都是对象"。
- **练习**：定义一个 `Tensor` 类，有 `shape` 和 `data` 两个属性。

### 第 7 课 · 模块、包、import
- **内容**：`import` 的机制、`__init__.py`、相对导入和绝对导入。TVM 的 `python/tvm/` 目录结构解析。
- **阅读**：浏览 `python/tvm/__init__.py`，看 TVM 暴露了哪些顶层符号。
- **练习**：创建一个自己的小包，理解 import 链路。

### 第 8 课 · 装饰器与上下文管理器
- **内容**：`@decorator` 语法糖的本质（函数作为一等公民）、`with` 语句和 `__enter__`/`__exit__`。这两个在 TVM 源码中大量使用。
- **阅读**：`python/tvm/ir/base.py` 找 `@register_node` 等装饰器的使用。
- **练习**：写一个计时的装饰器和一个文件读写的上下文管理器。

### 第 9 课 · FFI——Python 如何调用 C/C++
- **内容**：ctypes 基础、TVM 的 FFI 机制（`python/tvm/_ffi/`）。理解 Python 调用底层 C++ 函数的完整链路。
- **阅读**：`python/tvm/_ffi/` 目录。
- **练习**：用 ctypes 调用自己写的一个 C 函数 `int add(int, int)`。

### 第 10 课 · Python 单元测试
- **内容**：`pytest` 基础用法。TVM 的测试目录结构 `tests/`。看懂测试即读懂代码。
- **阅读**：浏览 `tests/python/`，找一个最简单的测试文件读。
- **练习**：为之前写的 `add` 函数写一个 pytest 测试。

---

## 第 2 单元：C++ 速通——能读懂即可（第 11-16 课）

### 第 11 课 · class、public/private、构造/析构
- **内容**：从 C 的 struct 过渡到 C++ 的 class。访问控制、构造函数、析构函数、成员函数。
- **练习**：把 C 的 `struct Point { int x, y; };` 改写成 C++ 的 class 版本。

### 第 12 课 · 继承、虚函数、多态
- **内容**：`virtual`、`override`、纯虚函数、抽象类。TVM 中大量用继承来组织 IR 节点。
- **阅读**：`include/tvm/ir/expr.h` 中的类继承关系。
- **练习**：画一张 TVM IR 节点的继承图。

### 第 13 课 · 模板与泛型
- **内容**：函数模板、类模板。TVM 中 `PackedFunc`、`NDArray` 等核心类型大量使用模板。
- **阅读**：`include/tvm/runtime/packed_func.h` 中模板的使用。
- **练习**：写一个模板函数 `max(a, b)`，能比较 int 和 float。

### 第 14 课 · 智能指针与内存管理
- **内容**：`shared_ptr`、`unique_ptr`、`weak_ptr`。TVM 中 `ObjectPtr`、`ObjectRef` 的引用计数机制。
- **阅读**：`include/tvm/runtime/object.h` 中 `ObjectPtr` 的定义。
- **练习**：写一个用 `shared_ptr` 管理的小程序，观察引用计数的变化。

### 第 15 课 · STL 常用容器
- **内容**：`std::vector`、`std::unordered_map`、`std::string`、`std::function`。这些在 TVM 源码中无处不在。
- **阅读**：随便打开 `src/` 下的一个 `.cc` 文件，统计 STL 容器的使用频率。
- **练习**：用 `vector` 和 `unordered_map` 写一个词频统计程序。

### 第 16 课 · 命名空间与代码组织
- **内容**：`namespace`、`using`、头文件(.h)和源文件(.cc)的组织方式。TVM 的命名空间结构：`tvm::runtime`、`tvm::tir`、`tvm::relax`。
- **练习**：画出 TVM 的 namespace 层级结构图。

---

## 第 3 单元：编译器原理基础（第 17-22 课）

### 第 17 课 · 中间表示（IR）的概念
- **内容**：为什么需要 IR？IR 的层次——高层 IR 靠近源代码、低层 IR 靠近机器。TVM 的 Relay(高层) + TIR(低层) 双层设计。
- **练习**：用纸笔将一个简单表达式 `(a+b)*c` 分别表示为：AST（抽象语法树）、三地址码、TIR 风格的循环嵌套。

### 第 18 课 · Pass 与 Visitor 模式
- **内容**：编译器中的 pass（优化遍）。Visitor 模式：遍历 IR 树做分析和变换。TVM 中的 `ExprVisitor` 和 `ExprMutator`。
- **阅读**：`include/tvm/ir/transform.h`（Pass 基础设施）。
- **练习**：用 C 语言写一个遍历二叉树的 visitor，分别做"打印所有节点"和"把所有叶子值翻倍"两个操作。

### 第 19 课 · 数据流图与计算图
- **内容**：神经网络本质上是数据流图。节点=操作（算子），边=数据流动（张量）。TVM 如何表示计算图。
- **练习**：在纸上画出 `y = ReLU(W * x + b)` 的计算图，标注每个节点的输入输出形状。

### 第 20 课 · 什么叫"lowering"（降低抽象）
- **内容**：编译的本质就是逐步 lowering：Python 模型 → Relay IR → TIR → LLVM/CUDA IR → 机器码。每一层丢失了一部分抽象信息，获得了更多的优化机会。
- **练习**：用 TVM 的 Python API 打印同一个算子在 Relay 层和 TIR 层的 IR 文本，对比差异。

### 第 21 课 · 调度（Schedule）与硬件
- **内容**：同样的计算有多种执行方式。循环分块(tiling)、向量化(vectorize)、并行化(parallel)、绑定到特定硬件。这些就是 schedule 原语。
- **阅读**：`python/tvm/te/schedule.py` 前 100 行，浏览 `Schedule` 类的方法列表。
- **练习**：手画一个 8x8 矩阵乘法的三种不同循环顺序（ijk, ikj, kij）。

### 第 22 课 · 算子与张量
- **内容**：什么是算子（operator）：conv2d、matmul、pooling。什么是张量（tensor）：多维数组。TVM 中的 `te.compute` 和 `te.placeholder`。
- **练习**：用 Python 定义一个 2D 卷积的 placeholder 和 compute。

---

## 第 4 单元：TVM Runtime——你的 C 语言根据地（第 23-30 课）

### 第 23 课 · Runtime 总览
- **内容**：Runtime 在整个 TVM 中的位置：部署端的最小运行时。它不编译，只负责加载和执行编译好的模型。源码结构导览。
- **阅读**：浏览 `src/runtime/` 所有文件名，建立目录认知。

### 第 24 课 · C Runtime API（上）
- **内容**：`c_runtime_api.cc` 精读。`TVM_DLL` 导出的 C 接口函数。`TVMArrayAlloc`、`TVMArrayFree` 等内存管理函数。
- **阅读**：`src/runtime/c_runtime_api.cc` 全文。
- **练习**：列出所有 `TVM_DLL` 导出的函数名，理解每个的用途。

### 第 25 课 · C Runtime API（下）
- **内容**：`TVMFuncCall`、`TVMModLoadFromFile` 等核心调用。理解 C 接口如何"薄薄地"封装 C++ 实现。
- **练习**：手写一个调用 `TVMFuncCall` 的伪代码，理解参数如何传递。

### 第 26 课 · Module——可加载的执行单元
- **内容**：`Module` 类。`module.cc` 精读。模块的加载、导出、序列化。`ModuleNode` 是各种后端模块的基类。
- **阅读**：`include/tvm/runtime/module.h`、`src/runtime/module.cc`。
- **练习**：画出 Module 的类继承图。

### 第 27 课 · PackedFunc——TVM 的万能胶水
- **内容**：`PackedFunc` 的设计哲学——用类型擦除统一所有函数调用。Python、C++、生成的代码都通过 PackedFunc 互相调用。
- **阅读**：`include/tvm/runtime/packed_func.h`。
- **练习**：用通俗的语言解释"为什么 PackedFunc 能让 Python 和 C++ 无缝互调"。

### 第 28 课 · NDArray——运行时的张量
- **内容**：`NDArray`（即 `DLTensor`）的内存布局、DLPack 标准。`ndarray.cc` 精读。
- **阅读**：`include/tvm/runtime/ndarray.h`、`3rdparty/dlpack/include/dlpack/dlpack.h`。
- **练习**：对比 DLPack 和你在 C 语言中用的多维数组，写出异同点。

### 第 29 课 · Object 系统——TVM 的反射基础
- **内容**：`Object`、`ObjectPtr`、`ObjectRef` 三层设计。类型注册和运行时反射。这是 TVM 中几乎所有数据结构的基类。
- **阅读**：`include/tvm/runtime/object.h`、`src/runtime/object.cc`。
- **练习**：画出 Object → ObjectPtr → ObjectRef 的关系图。

### 第 30 课 · Registry——全局注册表
- **内容**：`Registry` 的设计。`TVM_REGISTER_GLOBAL` 宏。Python 如何通过注册表找到 C++ 函数。
- **阅读**：`include/tvm/runtime/registry.h`。
- **练习**：在 TVM 源码中搜索 `TVM_REGISTER_GLOBAL`，找一个简单的注册实例，画出 Python → Registry → C++ 的调用链。

---

## 第 5 单元：TIR——张量级中间表示（第 31-38 课）

### 第 31 课 · TIR 概览
- **内容**：TIR 在 TVM 中的位置。它是"最接近循环"的 IR。和 LLVM IR 的关系（TIR → LLVM IR 是可以 lower 的）。
- **阅读**：`include/tvm/tir/` 目录下所有头文件名。
- **练习**：用 TVM 的 Python API 生成一个向量加法的 TIR 并打印，理解输出文本每一行的含义。

### 第 32 课 · TIR 的表达式系统
- **内容**：`PrimExpr`、`Var`、`IntImm`、`FloatImm`、`Add`、`Mul` 等。表达式节点树的构建。
- **阅读**：`include/tvm/tir/expr.h`。
- **练习**：手动画出表达式 `(a + b) * c` 在 TIR 中的节点树结构。

### 第 33 课 · TIR 的语句系统
- **内容**：`Stmt`、`For`、`LetStmt`、`BufferStore`、`BufferLoad`、`AttrStmt`。TIR 中"语句"即"做动作"。
- **阅读**：`include/tvm/tir/stmt.h`。
- **练习**：手写一个 TIR pseudo-code，表示"对一个长度为 N 的数组每个元素加 1"。

### 第 34 课 · TIR Visitor 与 Mutator
- **内容**：遍历 TIR 树做分析和变换。`StmtVisitor`、`StmtExprVisitor`、`StmtMutator`。
- **阅读**：`src/tir/transforms/` 中一个简单的 pass（如 `tvm/tir/transforms/storage_rewrite.cc` 的简化版）。
- **练习**：写一个 Visitor，遍历 TIR 语句树并打印每种语句类型的出现次数。

### 第 35 课 · TIR 核心优化 Pass（上）
- **内容**：`LowerCrossThreadReduction`、`InjectDoubleBuffer` 等。理解 pass 不改变计算语义，只改变执行方式。
- **阅读**：`src/tir/transforms/` 中选两个简单 pass 对比阅读。

### 第 36 课 · TIR 核心优化 Pass（下）
- **内容**：`StorageRewrite`、`LoopPartition`、`UnrollLoop`。循环展开和存储重写的实际效果。
- **练习**：用 TVM 的 Python API 对一个简单的 matmul 应用 `unroll` 和 `vectorize` 并对比性能。

### 第 37 课 · Buffer 与数据布局
- **内容**：`Buffer` 对象。数据在内存中的布局（行优先/列优先）。`BufferLoad`/`BufferStore` 的地址计算。
- **阅读**：`include/tvm/tir/buffer.h`。
- **练习**：画出一个 2x3 矩阵在 row-major 和 column-major 下的内存布局。

### 第 38 课 · TIR 构建与 lowering 流程
- **内容**：从 `te.compute` 到 TIR 的完整流程。`te.CreatePrimFunc`。理解 schedule 如何作用于 TIR。
- **练习**：用 Python 走通 `te.compute → te.create_schedule → tvm.lower → 打印 TIR` 的全流程。

---

## 第 6 单元：TE——算子表达与调度（第 39-44 课）

### 第 39 课 · Tensor Expression 入门
- **内容**：`te.placeholder`、`te.compute` 的使用。用纯 Python 描述张量计算。
- **练习**：用 TE 写一个 `C[i] = A[i] + B[i]` 的向量加法。

### 第 40 课 · Schedule 原语详解（上）
- **内容**：`split`（循环分块）、`fuse`（循环合并）、`reorder`（循环重排）。这三种是最基础的 schedule 操作。
- **阅读**：`python/tvm/te/schedule.py` 中 `split`、`fuse`、`reorder` 的实现。
- **练习**：对一个 64x64 的 matmul，尝试不同的 split 参数（factor=4, 8, 16）并打印变换后的 TIR。

### 第 41 课 · Schedule 原语详解（下）
- **内容**：`vectorize`（向量化）、`parallel`（并行化）、`unroll`（展开）、`bind`（绑定到线程/block）。
- **练习**：对一个向量加法应用 `parallel` 和 `vectorize`，观察生成的 TIR 差异。

### 第 42 课 · Compute 与 Schedule 分离的哲学
- **内容**：TVM 的核心设计理念——计算(what)和调度(how)分离。同样的计算，不同的 schedule 产生不同的硬件性能。
- **练习**：同一段 `te.compute`，分别写一个"CPU 友好"和"GPU 友好"的 schedule。

### 第 43 课 · AutoTVM——自动调优入门
- **内容**：手动调 schedule 参数太累。AutoTVM 的模板化调优：定义 tunable 的 knob，用机器学习搜索最优配置。
- **阅读**：`python/tvm/autotvm/` 目录。
- **练习**：用 AutoTVM 为 matmul 搜索最优的 tile size。

### 第 44 课 · TE 源码导读
- **内容**：`python/tvm/te/` 和 `src/te/` 的关键文件。TE 如何调用 C++ 后端做 IR 构建。
- **阅读**：`src/te/operation/` 下的核心文件。
- **练习**：画出 `te.compute` 从 Python 到生成 TIR 的调用链。

---

## 第 7 单元：Relay/Relax——高层图 IR（第 45-50 课）

### 第 45 课 · Relay IR 入门
- **内容**：Relay 是高层的计算图 IR。`Var`、`Constant`、`Call`、`Function`、`Let`。一个简单的 Relay 函数长什么样。
- **阅读**：`include/tvm/relay/expr.h`。
- **练习**：用 Python 构造一个 Relay 表达式 `fn(%x) { add(%x, 1) }` 并打印。

### 第 46 课 · Relay 的类型系统
- **内容**：`TensorType`、`TupleType`、`FuncType`。类型推导的基本思路。
- **阅读**：`include/tvm/relay/type.h`。
- **练习**：写出 `add(%x: Tensor[(3,4), float32], %y: Tensor[(3,4), float32])` 的类型签名。

### 第 47 课 · Relay Pass 管线
- **内容**：从 Relay IR 到 TIR 的 lowering 管线。关键 pass：类型推导、常量折叠、算子融合、内存规划。
- **阅读**：`src/relay/transforms/` 浏览 pass 列表。
- **练习**：用 Python 构建一个简单的两算子 Relay 程序，观察经过 pass 管线后的变化。

### 第 48 课 · 算子融合（Operator Fusion）
- **内容**：TVM 最重要的图优化之一。相邻算子合并为一个 kernel 减少内存访问。融合规则。
- **阅读**：`src/relay/transforms/fuse_ops.cc`。
- **练习**：画出一个 `Conv2D + BatchNorm + ReLU` 融合前后的计算图对比。

### 第 49 课 · Relax——下一代 IR
- **内容**：Relax 是 Relay 的演进版本。支持动态形状、控制流。`relax.Var`、`relax.Call` 的基本使用。
- **阅读**：`include/tvm/relax/` 目录。
- **练习**：对比同一个计算在 Relay 和 Relax 中的表示差异。

### 第 50 课 · 从 PyTorch 模型到 TVM
- **内容**：`torchscript` → `relay.frontend.from_pytorch` → 编译 → 部署。完整的前端导入流程。
- **练习**：导出一个 PyTorch 的 ResNet-18，用 TVM 编译并在 CPU 上跑推理。

---

## 第 8 单元：代码生成与目标后端（第 51-56 课）

### 第 51 课 · Target 系统
- **内容**：`Target` 对象表示编译目标硬件。`tvm.target.cuda()`、`tvm.target.llvm()`。Target 如何影响编译决策。
- **阅读**：`include/tvm/target/`、`python/tvm/target/`。
- **练习**：用不同 target 编译同一个函数，对比生成的代码。

### 第 52 课 · LLVM 后端
- **内容**：TVM 主要用 LLVM 生成 CPU 代码。`codegen_llvm.cc` 精读。TIR → LLVM IR 的映射关系。
- **阅读**：`src/target/llvm/codegen_llvm.cc`。
- **练习**：用 TVM 生成 LLVM IR 并手动阅读，找 TIR for 循环对应的 LLVM IR 结构。

### 第 53 课 · CUDA 后端
- **内容**：GPU 编程模型回顾（grid/block/thread）。TVM 如何生成 CUDA kernel。线程绑定。
- **阅读**：`src/target/cuda/codegen_cuda.cc`。
- **练习**：用 TVM 编译一个 matmul 到 CUDA，阅读生成的 CUDA 源代码。

### 第 54 课 · 其他后端概览
- **内容**：Vulkan、Metal、OpenCL、Hexagon 等后端的设计共性。每个后端的 Codegen 类继承同一个基类。
- **阅读**：浏览 `src/target/` 下各子目录的名称。
- **练习**：对比两个不同后端（如 CUDA 和 Vulkan）生成的代码，找共性。

### 第 55 课 · BYOC——Bring Your Own Codegen
- **内容**：如何为 TVM 添加新的硬件后端。BYOC 框架。`codegen_c` 作为最简单的参考实现。
- **阅读**：`src/target/codegen.cc`、`src/target/codegen_c_host.cc`。
- **练习**：尝试理清"如果要给一个假想的硬件添加后端，需要实现哪几个接口"。

### 第 56 课 · 代码生成的验证与调试
- **内容**：生成的代码怎么确认真的是对的？TVM 的 `tvm.testing` 工具。用 `tvm.build` + 实际运行验证正确性。
- **练习**：对同一个算子，对比 TVM 生成的输出和 NumPy 的参考输出是否一致。

---

## 第 9 单元：实战与进阶（第 57-60 课）

### 第 57 课 · 端到端项目：为 STM32 部署一个手势识别模型
- **内容**：从训练好的 TFLite 模型开始，用 TVM 编译 → 生成 C 代码 → 集成到嵌入式工程中。调用 `c_runtime_api` 加载和执行。
- **练习**：写出你在嵌入式 main.c 中调用 TVM runtime 的伪代码。

### 第 58 课 · 为 TVM 贡献一个算子
- **内容**：TVM 的社区贡献流程。从 issue 中找一个"good first issue"。理解贡献的完整链路：代码 → 测试 → PR。
- **阅读**：`CONTRIBUTORS.md`。
- **练习**：在 TVM issue 列表里找一个简单的 feature request，尝试理解它的需求。

### 第 59 课 · 性能调优大赛
- **内容**：给定一个 GEMM（矩阵乘法），用上你学过的所有知识（tiling, vectorize, unroll, parallel, cache），尝试接近硬件理论峰值。
- **练习**：不断调整 schedule 参数，记录每次的性能，画出收敛曲线。

### 第 60 课 · 路在何方——进一步的学习方向
- **内容**：总结整个学习旅程。根据你的兴趣推荐深入方向：
  - 继续深入 Runtime → 嵌入式部署、TinyML
  - 继续深入 IR/Pass → 编译器研发
  - 继续深入 AutoTVM → 自动调优、ML for Systems
  - 继续深入 Codegen → 新硬件适配
- **练习**：写一份你自己的"下一步学习计划"，选择你最有热情的方向。

---

## 附录：课程文件索引

| 单元 | 课次 | 核心代码目录 | 主要语言 |
|------|------|-------------|----------|
| 0 起航 | 1-3 | `CMakeLists.txt`, `README.md` | Shell/cmake |
| 1 Python | 4-10 | `python/tvm/` | Python |
| 2 C++ | 11-16 | `include/tvm/`, `src/` | C++ |
| 3 编译器基础 | 17-22 | `include/tvm/ir/`, `python/tvm/te/` | Python/C++ |
| 4 Runtime | 23-30 | `src/runtime/`, `include/tvm/runtime/` | C/C++ |
| 5 TIR | 31-38 | `include/tvm/tir/`, `src/tir/` | C++ |
| 6 TE | 39-44 | `python/tvm/te/`, `src/te/` | Python/C++ |
| 7 Relay/Relax | 45-50 | `include/tvm/relay/`, `src/relax/` | C++/Python |
| 8 Codegen | 51-56 | `src/target/` | C++ |
| 9 实战 | 57-60 | 综合 | 综合 |

---

## 学习建议

1. **不要跳课**。课程是严格循序渐进的，第 23 课依赖第 11 课的知识。
2. **每课必动手**。看代码不算学完，写完练习才算。
3. **用 `git grep` 追踪符号**。看到一个不认识的类名/函数名，立刻在 TVM 源码中 grep 它的定义。
4. **笔记即理解**。每学完一课，用自己能看懂的语言写 3-5 句话总结。
5. **不懂就问**。遇到卡住的概念可以让我解释——编译器领域有些概念需要反复琢磨才能内化。
