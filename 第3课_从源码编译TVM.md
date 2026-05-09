# 第 3 课 · 从源码编译 TVM

> 学习时间：1-2 小时
> 前置要求：第 2 课（理解 TVM 的整体架构）

---

## 一、为什么需要从源码编译？

你已经知道，TVM 是一个编译器框架。要真正开始用它，第一件事就是把它**编译出来**。

从源码编译有三个好处：

1. **你能看到整个项目的结构。** 下载源码、配置、编译的过程，就是第一次全面地"摸"一遍 TVM 的骨架。
2. **你可以按需定制。** TVM 支持很多后端（CUDA、OpenCL、Vulkan...），不是每个你都需要。从源码编译允许你只打开自己需要的选项。
3. **你会获得"编译成功"的即时反馈。** 作为 C 程序员，这是你最熟悉的正反馈——一堆源文件变成一个能跑的东西。

本课的目标很简单：**把 TVM 编译出来，在 Python 里 `import tvm` 不报错。**

---

## 二、准备工作

### 2.1 你需要什么

| 工具 | 用途 | 最低版本 |
|------|------|---------|
| **CMake** | 构建系统，生成 Makefile | ≥ 3.18 |
| **C/C++ 编译器** | 编译 C/C++ 源码 | GCC ≥ 7.5 / Clang / MSVC |
| **Python** | TVM 的前端接口 | ≥ 3.8 |
| **LLVM**（可选但强烈推荐） | CPU 代码生成后端 | ≥ 15 |

如果你只是想让 TVM 跑起来，**LLVM 可以先不装**。但没有 LLVM 的话 TVM 只能做有限的编译——后面大部分课程都会用到 LLVM，建议现在一起装好。

### 2.2 获取 TVM 源码

```bash
git clone --recursive https://github.com/apache/tvm.git
cd tvm
```

注意 `--recursive` 参数：TVM 依赖一些第三方库（如 dlpack、compiler-rt），它们作为 git submodule 存在，`--recursive` 会一并拉下来。

如果忘了加 `--recursive`，可以补：

```bash
git submodule update --init --recursive
```

---

## 三、理解 CMakeLists.txt 的顶层结构

在编译之前，先读一下 `CMakeLists.txt` 的顶层结构。不是要读懂每一行，而是理解它的"骨架"。

### 3.1 打开 CMakeLists.txt

TVM 源码根目录下的 `CMakeLists.txt` 就是构建的入口。我们来分段看它的结构：

```cmake
# 第 1-2 行：最低版本和项目名称
cmake_minimum_required(VERSION 3.18)
project(tvm C CXX)

# 第 5-16 行：引入工具函数和查找脚本
include(cmake/utils/Utils.cmake)
include(cmake/utils/FindCUDA.cmake)
include(cmake/utils/FindLLVM.cmake)
# ... 其他 Find 脚本

# 第 17-23 行：加载用户的 config.cmake
if(EXISTS ${CMAKE_BINARY_DIR}/config.cmake)
  include(${CMAKE_BINARY_DIR}/config.cmake)
else()
  if(EXISTS ${CMAKE_SOURCE_DIR}/config.cmake)
    include(${CMAKE_SOURCE_DIR}/config.cmake)
  endif()
endif()

# 第 25-101 行：用 tvm_option 宏定义所有编译选项
tvm_option(USE_CUDA "Build with CUDA" OFF)
tvm_option(USE_LLVM "Build with LLVM" OFF)
tvm_option(USE_OPENCL "Build with OpenCL" OFF)
# ... 约 40 个选项
```

**关键认知**：`CMakeLists.txt` 不是让你直接改的。编译选项的默认值在这里声明（都是 `OFF`），你通过 `config.cmake` 来覆盖它们。

### 3.2 `tvm_option` 是什么

`tvm_option` 是 TVM 自定义的 cmake 宏，定义在 `cmake/utils/Utils.cmake` 里。它的作用等价于：

```cmake
# tvm_option(USE_CUDA "Build with CUDA" OFF)
# 等价于：
set(USE_CUDA OFF)
# 但 tvm_option 不会覆盖用户已经设置的值，并且会生成更清晰的 cmake 输出
```

这意味着：**如果你在 `config.cmake` 里写了 `set(USE_CUDA ON)`，`CMakeLists.txt` 里的 `tvm_option(USE_CUDA ... OFF)` 不会覆盖你。**

### 3.3 CMakeLists.txt 的主体流程

选项声明完之后，`CMakeLists.txt` 做的事情是：

1. 根据你打开的选项，引入对应的 cmake 子模块（`src/` 下的 `CMakeLists.txt`）
2. 链接对应的第三方库
3. 编译 `libtvm.so`（核心编译器）和 `libtvm_runtime.so`（运行时）
4. 编译 Python 绑定（`tvm` 模块）

你不必现在就看懂每一行。关键是建立**心智模型**：`CMakeLists.txt` 是一张"总菜单"，`config.cmake` 是你"勾选的菜"。

---

## 四、配置 config.cmake

### 4.1 复制模板

```bash
mkdir build
cp cmake/config.cmake build/
```

`cmake/config.cmake` 是模板文件。你复制到 `build/` 目录下，然后在自己的副本上修改——不会被 git 追踪。

### 4.2 编辑 config.cmake：最小可用配置

打开 `build/config.cmake`，至少要改一项：

```cmake
# 把这一行
set(USE_LLVM OFF)
# 改成
set(USE_LLVM ON)
```

**LLVM 是 TVM CPU 编译的基石**。后面所有课程都会用到 CPU target，所以这一项必须打开。

如果你的机器装了 NVIDIA 显卡并且装了 CUDA，还可以打开：

```cmake
set(USE_CUDA ON)
```

其他选项暂时不需要动。我们的原则是：**先用最小配置让 TVM 跑起来，之后再按需添加。**

### 4.3 config.cmake 里有什么

浏览一遍 `cmake/config.cmake`，你会发现它分两大块：

- **Backend runtimes**：各种硬件后端开关（CUDA、ROCm、OpenCL、Vulkan、Metal、Hexagon 等）
- **Contrib libraries**：可选的加速库（cuDNN、cuBLAS、MKL、DNNL、TensorRT 等）

现在你认识每个选项的名字就够了。以后做特定硬件的优化时，你会回来调整这些选项。

---

## 五、编译

### 5.1 生成构建文件

```bash
cd build
cmake ..
```

`cmake ..` 的意思是：用上级目录（TVM 根目录）的 `CMakeLists.txt`，在当前目录（`build/`）生成构建文件。

cmake 会输出一长串检查信息，告诉你在你的系统上找到了什么、没找到什么。重点看最后几行——如果成功，你会看到类似：

```
-- Configuring done
-- Generating done
-- Build files have been written to: /path/to/tvm/build
```

### 5.2 make -j 编译

```bash
make -j$(nproc)    # Linux/macOS
# 或
cmake --build . --config Release --parallel    # Windows (MSVC)
```

`-j$(nproc)` 告诉 make 用所有 CPU 核心并行编译。TVM 源码量很大（`src/` 下有数百个 `.cc` 文件），用单核心要等很久。

编译时间取决于你的机器配置。典型值：
- 8 核 CPU：约 5-10 分钟
- 4 核 CPU：约 15-20 分钟

### 5.3 常见的编译问题

**问题 1：LLVM 没找到**

```
CMake Error: Could not find LLVM
```

解决：安装 LLVM 15+ 后再跑 cmake。或者先在 `config.cmake` 中保持 `USE_LLVM OFF`，先编译出一个最小版本。

**问题 2：submodule 没拉全**

```
fatal error: dlpack/dlpack.h: No such file or directory
```

解决：运行 `git submodule update --init --recursive`

**问题 3：内存不够编译被 kill**

解决：减少并行度，比如 `make -j2`

---

## 六、验证安装

### 6.1 设置 Python 路径

TVM 的 Python 包在源码的 `python/` 目录下。要让 `import tvm` 工作，需要把这个目录加到 Python 的搜索路径中：

```bash
# 临时方案（每次打开终端都要执行）
export PYTHONPATH=/path/to/tvm/python:$PYTHONPATH

# 永久方案：把上面这行加到 ~/.bashrc 或 ~/.zshrc 里
echo 'export PYTHONPATH=/path/to/tvm/python:$PYTHONPATH' >> ~/.bashrc
```

或者用软链接：

```bash
ln -s /path/to/tvm/python/tvm /path/to/your/python/site-packages/tvm
```

### 6.2 终极测试：import tvm

```bash
python -c "import tvm; print(tvm.__version__)"
```

如果打印出一串版本号（比如 `0.14.dev0`），那么恭喜你——TVM 编译成功了。

再做一个稍微复杂一点的测试：

```python
import tvm
from tvm import te

# 定义一个简单的向量加法
n = te.var("n")
A = te.placeholder((n,), name="A")
B = te.placeholder((n,), name="B")
C = te.compute((n,), lambda i: A[i] + B[i], name="C")

print("TVM 安装成功！")
print("向量加法算子定义完成。")
```

不报错 = 你的 TVM 环境已经具备了。

### 6.3 你编译出了什么

编译完成后，`build/` 目录下最重要的产物：

| 文件 | 作用 |
|------|------|
| `libtvm.so`（Linux）/ `libtvm.dylib`（macOS） | TVM 核心编译器库 |
| `libtvm_runtime.so` | TVM 最小运行时（可单独部署） |
| `tvm/libtvm.so` 或类似路径 | Python 模块的 C++ 绑定 |

Python 中 `import tvm` 时，先加载 Python 代码（`python/tvm/__init__.py`），然后通过 FFI 加载编译出的 `.so` 文件，最终调用到底层 C++ 函数。

---

## 七、本课练习

### 练习 1：画出编译流程图（必做）

在纸上画出 TVM 从源码到可用的完整流程：

```
源码 clone → (  ) → (  ) → (  ) → (  ) → import tvm
```

在括号里填入正确的步骤。然后在每一步旁边标注：这一步的输入是什么，输出是什么。

### 练习 2：读懂 CMakeLists.txt 的前 100 行（必做）

打开 TVM 根目录下的 `CMakeLists.txt`，逐行读前 100 行。遇到不懂的 cmake 语法（如 `include()`、`if()`、`set()`）就去搜索一下这个命令的含义。

回答这几个问题：
1. `project(tvm C CXX)` 告诉了 cmake 什么？
2. `config.cmake` 是在哪个阶段被引入的（第几行）？
3. `tvm_option(USE_LLVM "Build with LLVM" OFF)` 中的 `OFF` 是什么意思？它等于"禁用 LLVM"吗？

### 练习 3：修改配置重新编译（选做）

修改 `build/config.cmake` 中的某一项（比如把 `SUMMARIZE` 改成 `ON`），重新运行 `cmake .. && make -j$(nproc)`。观察 cmake 输出末尾是否多出了一段选项总结。

然后去看 `cmake/utils/Summary.cmake`，理解这个总结是怎么生成的。

---

## 八、本课要点回顾

1. TVM 用 CMake 做构建，`CMakeLists.txt` 是入口，`config.cmake` 是用户配置
2. `tvm_option` 宏保护了用户配置不被默认值覆盖——这是 TVM 构建系统的一个重要设计
3. 编译流程：`cmake ..`（生成构建文件）→ `make -j`（编译）→ `export PYTHONPATH`（让 Python 找到 tvm）
4. 最小配置：LLVM ON，其他 OFF。先跑起来再说
5. 验证成功：`import tvm` 不报错，并且能调用 `tvm.te.compute` 等 API

---

## 九、阅读材料

- TVM 源码根目录下的 `CMakeLists.txt`（前 100 行）
- `cmake/config.cmake` 模板（全部浏览一遍，不需要逐行读懂）
- [TVM 官方安装文档](https://tvm.apache.org/docs/install/from_source.html)
- [CMake 官方教程（Step 1）](https://cmake.org/cmake/help/latest/guide/tutorial/A%20Basic%20Starting%20Point.html) —— 如果你对 CMake 本身不熟悉

---

*下一课预告：TVM 编译好了，但我们发现 TVM 的上层接口全是 Python。从下一课开始，我们系统地学习 Python——刚好够看懂 TVM 源码的程度。*
