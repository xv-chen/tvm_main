# 第 7 课 · 模块、包、import

> 学习时间：1-2 小时
> 前置要求：第 6 课（类与对象）

---

## 一、问题：代码分散在多个文件里怎么办？

上一课你写了一个 `Tensor` 类，放在一个 `.py` 文件里。但 TVM 有几百个 `.py` 文件——它们是怎么互相找到彼此的？

先看一下 TVM 的 Python 代码规模：

```bash
# python/tvm/ 目录下
find python/tvm -name "*.py" | wc -l
# 输出：400+ 个文件
```

400 多个文件，分布在不同子目录里，每个文件定义了一些类、函数、变量。当你在 Python 里写 `import tvm` 时，这 400 多个文件是怎么"组装"起来的？

答案就是 Python 的**模块系统**。本课就来拆解它。

---

## 二、模块：一个 `.py` 文件就是一个模块

### 2.1 最简单的 import

假设你有一个文件 `utils.py`：

```python
# utils.py
def add(a, b):
    return a + b

def multiply(a, b):
    return a * b

PI = 3.14159
```

在另一个文件（或者 Python 交互环境）中：

```python
import utils                    # 导入整个模块

print(utils.add(3, 5))         # 8 —— 用 utils.xxx 访问
print(utils.PI)                # 3.14159
```

这和 C 语言的 `#include` 有点像，但本质不同：

| 特性 | C `#include` | Python `import` |
|------|-------------|----------------|
| 机制 | 预处理器把文件内容**复制粘贴**到当前位置 | 运行时**执行**目标文件，创建一个模块对象 |
| 命名空间 | 引入的符号直接进入当前作用域 | 默认放在独立的命名空间（`utils.xxx`） |
| 重复导入 | 用 `#ifndef` 防止重复 | Python 自动缓存，第二次 `import` 不重新执行 |

**Python 的 `import` 不是复制粘贴，而是执行。** 当你写 `import utils` 时，Python 实际做了三件事：

1. 找到 `utils.py` 文件
2. **从头到尾执行**这个文件
3. 把执行结果封装成一个**模块对象**，赋值给变量 `utils`

### 2.2 import 的三种写法

```python
# 写法一：导入整个模块（推荐，最清晰）
import utils
utils.add(3, 5)          # 需要加前缀

# 写法二：从模块中导入特定的名字
from utils import add, PI
add(3, 5)                # 不需要加前缀
print(PI)

# 写法三：导入所有公开的名字（不推荐）
from utils import *
# 会把 utils.py 里所有不以 _ 开头的名字都导入
```

TVM 源码中这三种都有。一般来说：
- `import os`、`import sys` —— 标准库用写法一
- `from .base import TVMError` —— 包内相对导入用写法二
- `from .runtime import *` —— TVM 的 `__init__.py` 偶尔用写法三（但不推荐你模仿）

### 2.3 模块只执行一次

```python
# 即使你写两次 import，utils.py 也只执行一次
import utils      # 第一次：找到并执行 utils.py
import utils      # 第二次：Python 发现已经导过了，直接返回缓存的模块
```

Python 内部用 `sys.modules`（一个字典）保存所有已导入的模块。这也是为什么循环导入不会死循环——第二次 import 发现模块已在 `sys.modules` 中时，就直接返回，不再重复执行。

---

## 三、包：一个目录就是一个包

### 3.1 从模块到包

当代码规模变大，一个 `utils.py` 不够用了。你需要一个 `utils/` 目录，下面有多个文件：

```
utils/
├── __init__.py       # 这个文件的存在让 utils/ 变成了一个"包"
├── math_ops.py
├── string_ops.py
└── io_ops.py
```

**关键：`__init__.py` 文件**。这个文件的存在告诉 Python："这个目录是一个包，可以 import"。它可以为空，也可以写初始化代码。

```python
# 导入一个包
import utils                          # 执行 utils/__init__.py
from utils.math_ops import add        # 导入包内的子模块
from utils import math_ops            # 另一种写法
```

### 3.2 `__init__.py` 的作用

`__init__.py` 在三件事上很重要：

**第一：标记目录为包。** Python 3.3+ 允许 implicit namespace packages（没有 `__init__.py` 也算包），但显式写出 `__init__.py` 仍是推荐做法——TVM 的所有子目录都有 `__init__.py`。

**第二：初始化包。** 在包被 import 时会自动执行 `__init__.py`。

**第三：控制包的公开接口。** 通过 `__init__.py` 决定外部 `import` 这个包时能看到哪些符号。

### 3.3 相对导入和绝对导入

这是本课最重要的概念。先看文件结构：

```
tvm/
├── __init__.py
├── base.py            # 定义了 TVMError, __version__
├── ir/
│   ├── __init__.py
│   └── module.py      # 定义了 IRModule
└── runtime/
    ├── __init__.py
    └── _tensor.py     # 定义了 device, cpu, cuda 等
```

现在，如果 `tvm/__init__.py` 想要引用 `base.py` 中的 `TVMError`（同目录下的兄弟文件），有两种写法：

```python
# 绝对导入（从包的根开始写完整路径）
from tvm.base import TVMError

# 相对导入（用 . 表示当前目录）
from .base import TVMError
```

TVM 源码中**大量使用相对导入**。打开 `python/tvm/__init__.py`（约 80 行），几乎每一行都是相对导入：

```python
# python/tvm/__init__.py 的真实片段
from .base import TVMError, __version__, _RUNTIME_ONLY   # .base = tvm.base
from .runtime import Object                                # .runtime = tvm.runtime
from .ir import IRModule                                   # .ir = tvm.ir
from . import te                                            # .te = tvm.te（导入子包）
```

相对导入的规则：
- `.` = 当前目录
- `..` = 上级目录
- `.module` = 当前包里的 module 模块
- `..sibling` = 上级包里的 sibling 模块

**为什么用相对导入而不是绝对导入？** 因为包的名字可能变。如果将来 TVM 改名为 `apache_tvm`，所有 `from tvm.xxx import ...` 的绝对路径都要改，而 `from .xxx import ...` 的相对路径不需要。

---

## 四、深入 TVM 的 `__init__.py`

现在我们来精读 `python/tvm/__init__.py`。不要怕——它只有约 80 行有效代码，我们逐段看。

### 4.1 头部：许可证和 docstring

```python
# isort: skip_file
# Licensed to the Apache Software Foundation (ASF) ...
"""TVM: Open Deep Learning Compiler Stack."""
```

`# isort: skip_file` 告诉 isort 工具（import 排序工具）不要重新排列这个文件的 import 顺序——因为这些 import 的先后顺序是有意设计的。

### 4.2 标准库 import

```python
import multiprocessing
import sys
import os
```

这些是 Python 标准库，不是 TVM 自己的模块。

### 4.3 FFI 模块（必须最先加载）

```python
# ffi module must load first
from tvm_ffi import register_object, register_global_func, get_global_func
```
这里告诉你两个信息：
1. TVM 的 Python 包依赖一个叫 `tvm_ffi` 的底层绑定模块（它是 C++ 编译出来的）
2. 注释说"must load first"——因为后续模块在 import 时会用到这些函数

### 4.4 逐层"暴露"顶层符号

```python
# top-level alias
from .base import TVMError, __version__, _RUNTIME_ONLY

# tvm.runtime
from .runtime import Object
from .runtime._tensor import device, cpu, cuda, opencl, vulkan, metal
from .runtime._tensor import vpi, rocm, ext_dev, hexagon
from .runtime import DataType, DataTypeCode

# tvm.ir
from .ir import IRModule
from .ir import transform
from .ir import instrument
from . import ir
```

注意这个模式：每个子包的符号被"提升"到了 `tvm` 的顶层命名空间。

比如 `device` 实际定义在 `tvm/runtime/_tensor.py` 里，但 `__init__.py` 写了 `from .runtime._tensor import device`，所以你可以在代码中直接写 `tvm.device` 而不是 `tvm.runtime._tensor.device`。

**这就是 `__init__.py` 的核心作用之一：定义包的公开接口，隐藏内部结构。**

### 4.5 条件导入

```python
# Relax contain modules that are only available in compiler package
if not _RUNTIME_ONLY:
    from . import relax
```

TVM 有两种编译模式：完整编译（包含编译器）和 Runtime-Only（只包含运行时）。`relax` 模块只在完整编译时可用。`__init__.py` 通过 `_RUNTIME_ONLY` 变量做了条件导入。

### 4.6 注册 excepthook

```python
sys.excepthook = tvm_wrap_excepthook(sys.excepthook)
```

最后几行是 TVM 的异常处理包装。这不影响你对 import 机制的理解，可以先跳过。

---

## 五、TVM 的 `python/tvm/` 目录结构全貌

```
python/tvm/
├── __init__.py          ← 入口：决定 import tvm 能看到什么
├── base.py              ← TVMError, __version__ 等基础定义
├── error.py             ← 错误类型
├── ffi.py               ← Python 调用 C++ 的接口
├── support.py           ← 工具函数
├── libinfo.py           ← 库版本信息
│
├── arith/               ← 算术表达式分析
├── driver/              ← build(), compile() 的入口
│   └── build_module.py
├── exec/                ← 执行引擎（部分代码已 deprecated）
├── ir/                  ← IR 基础设施（IRModule, transform, type 等）
│   ├── __init__.py
│   ├── base.py          ← Node, Object 的 Python 端
│   ├── module.py
│   ├── transform.py
│   └── type.py
├── relax/               ← Relax IR（下一代图 IR）
├── runtime/             ← 运行时（Object, NDArray, Module 等）
│   ├── __init__.py
│   ├── _tensor.py       ← device, cpu, cuda 等
│   └── module.py
├── s_tir/               ← TIR 的 script 方言
├── script/              ← TVMScript（Python 方言写的 TIR）
├── target/              ← 编译目标（llvm, cuda, metal 等）
├── te/                  ← Tensor Expression（算子表达）
├── tirx/                ← TIR 扩展
├── topi/                ← 标准算子库（TVM Operator Inventory）
└── contrib/             ← 第三方库集成
```

你不必现在记住每个目录。关键是建立心智模型：**`__init__.py` 是一棵树的根（root），每个子目录的 `__init__.py` 是该子树的根。import 就是沿着这棵树找到你需要的符号。**

---

## 六、动手：创建你自己的包

把本课知识落到实践。我们来创建一个叫 `mylib` 的小包。

### 6.1 目录结构

```
mylib/
├── __init__.py
├── tensor.py          # 定义 Tensor 类（上一课的练习）
└── ops/
    ├── __init__.py
    └── math_ops.py    # 定义 add, multiply 等函数
```

### 6.2 各文件内容

**`mylib/tensor.py`**（把上一课的 Tensor 类放进来）：

```python
class Tensor:
    def __init__(self, shape, data):
        self.shape = shape
        self.data = data

    def total_elements(self):
        result = 1
        for dim in self.shape:
            result *= dim
        return result
```

**`mylib/ops/math_ops.py`**：

```python
def add(a, b):
    return a + b

def multiply(a, b):
    return a * b
```

**`mylib/ops/__init__.py`**：

```python
# 子包的 __init__.py，把内部的函数"暴露"出来
from .math_ops import add, multiply
```

这样写之后，外部可以用 `from mylib.ops import add` 而不需要知道 `add` 实际定义在 `math_ops.py` 里。

**`mylib/__init__.py`**（根 `__init__.py`）：

```python
# 提升子模块到包的顶层
from .tensor import Tensor
from . import ops
```

### 6.3 测试你的包

在 `mylib/` 的上级目录打开 Python 交互环境：

```python
>>> import mylib
>>> t = mylib.Tensor((2, 3), [1, 2, 3, 4, 5, 6])
>>> print(t.total_elements())   # 6

>>> from mylib.ops import add
>>> add(3, 5)                    # 8
```

现在追踪整个 import 链路：

```
import mylib
  → mylib/__init__.py 被执行
    → from .tensor import Tensor
      → mylib/tensor.py 被执行
        → class Tensor 被定义
    → from . import ops
      → mylib/ops/__init__.py 被执行
        → from .math_ops import add, multiply
          → mylib/ops/math_ops.py 被执行
```

这就是 import 的完整链路。TVM 的 `import tvm` 做的也是一样的事情——只不过更大、更多、更深。

---

## 七、常见 import 问题

### 7.1 ModuleNotFoundError

```python
>>> import mylib
ModuleNotFoundError: No module named 'mylib'
```

原因：Python 在 `sys.path` 里找不到 `mylib`。解决：
- 把 `mylib` 所在的目录加到 `PYTHONPATH`
- 或者在 `mylib` 的上级目录启动 Python

### 7.2 循环导入

```python
# a.py
from b import foo

# b.py
from a import bar
```

两个模块互相 import。Python 不会死循环，但有可能某个名字还没被定义就被 import 了，导致 `ImportError`。解决方案通常是：重新组织代码结构，让依赖关系变成单向的。

### 7.3 `__init__.py` 写太多

有些新手在 `__init__.py` 里写业务逻辑，这不是好习惯。`__init__.py` 应该**薄薄一层**——只管"暴露符号"，不负责任何真正的计算逻辑。

---

## 八、本课练习

### 练习 1：创建自己的包（必做）

按第六节的指导，创建 `mylib` 包：
1. 创建目录结构（`mylib/`、`mylib/ops/`）
2. 写三个文件的 `__init__.py`
3. 写 `tensor.py`（包含 `Tensor` 类）
4. 写 `ops/math_ops.py`（包含 `add`、`multiply` 函数）
5. 在 Python 交互环境中成功执行 `import mylib` 和 `from mylib.ops import add`

如果你的 import 报错，不要慌张——仔细读错误信息，它是帮你定位问题最好的线索。

### 练习 2：追踪 TVM 的一个 import 链路（必做）

打开 `python/tvm/__init__.py`。找一行 import，比如：

```python
from .runtime import Object
```

然后做三次跳转：
1. 打开 `python/tvm/runtime/__init__.py`，找到 `Object` 实际定义在哪里（通常是 `from .xxx import Object`）
2. 打开那个文件，找到 `class Object` 的定义
3. 画出完整的链路：`from .runtime import Object` → `__init__.py` → 实际定义文件

这个练习的目的是：**让你以后读 TVM 源码时，能快速从 import 语句定位到符号的真实定义位置。**

### 练习 3：对比绝对导入和相对导入（选做）

把你 `mylib/__init__.py` 中的相对导入改成绝对导入（`from mylib.tensor import Tensor`），看看效果是否相同。然后想：
- 如果将来把 `mylib` 改成 `mylib_v2`，哪个改动更小？

### 练习 4：浏览 TVM 的子包（选做）

打开 `python/tvm/` 目录，随便选三个子目录，打开它们的 `__init__.py` 看看。你会发现有些 `__init__.py` 是空的（如 `python/tvm/contrib/__init__.py`），有些很复杂（如 `python/tvm/relax/__init__.py`）。

回答一个问题：为什么 `contrib` 的 `__init__.py` 可以是空的？空 `__init__.py` 的作用是什么？（提示：如果 `__init__.py` 是空的，`from .contrib import rocm` 还能工作吗？能——因为 Python 可以继续去 `contrib/rocm.py` 找。）

---

## 九、本课要点回顾

1. Python 中一个 `.py` 文件就是一个**模块**，一个包含 `__init__.py` 的目录就是一个**包**
2. `import xxx` 不是复制粘贴，是**执行**那个文件并创建模块对象。第二次 import 不会重新执行（有缓存）
3. **相对导入**（`from .base import TVMError`）比绝对导入（`from tvm.base import TVMError`）更适合包内引用——改了包名也不需要动导入语句
4. `__init__.py` 有两个核心作用：标记包、控制包的公开接口（把内部符号提升到顶层）
5. TVM 的 `python/tvm/__init__.py` 就是一棵树的根——通过几百个相对导入把所有子包的符号组装成一个统一的 `tvm` 命名空间
6. 遇到 `ModuleNotFoundError`，先检查 `sys.path` 和你的 Python 启动目录

---

## 十、阅读材料

- [Python 官方教程 第 6 章：模块](https://docs.python.org/3/tutorial/modules.html) —— 覆盖了模块、包、相对导入
- `python/tvm/__init__.py` —— 逐行精读，体会"符号提升"的模式
- 选一个子包（如 `python/tvm/ir/`），打开它的 `__init__.py`，和根 `__init__.py` 对比阅读

---

*下一课预告：你也许注意到 TVM 源码中很多函数有 `@register_node` 之类的 `@` 前缀——这就是装饰器。下一课我们学装饰器和上下文管理器（`with` 语句），这两个是 TVM 代码里 Python 魔力的来源。*
