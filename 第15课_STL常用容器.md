# 第 15 课 · STL 常用容器

> 学习时间：1-2 小时
> 前置要求：第 14 课（智能指针）

---

## 一、STL 是什么，为什么必须学它？

**STL（Standard Template Library）** 是 C++ 的标准模板库，提供了一套现成的容器、算法和工具。

在 C 语言里，你需要自己实现链表、哈希表、动态数组。在 C++ 里，STL 已经帮你写好了——高质量、类型安全、高性能的版本。

看一下 TVM 源码中 STL 的使用频率。打开任意一个 `src/` 下的 `.cc` 文件，比如 `src/runtime/module.cc`：

```cpp
#include <cstring>
#include <unordered_set>       // STL 容器
// ...
std::string target = target_str;  // STL 的字符串
std::string f_name;               // 又一个
```

在整个 TVM 源码中，`std::string`、`std::vector`、`std::unordered_map`、`std::function` 几乎**每个文件都在用**。不学 STL，你就读不懂 TVM 的 C++ 代码。

**好消息**：你会 C 语言，这些容器的概念你早就见过了——只是换了个更安全、更方便的版本。

---

## 二、`std::string` —— 不需要 `strcat` 的字符串

### 2.1 对比 C 的字符串

```c
// C 语言：字符串是 char 数组，操作靠标准库函数
char name[32];
strncpy(name, "TVM Compiler", 31);
name[31] = '\0';               // 容易忘记

char* full = malloc(strlen(name) + 10);
strcpy(full, name);
strcat(full, " v0.1");         // 拼接很繁琐
// 还要记得 free(full)
```

```cpp
// C++：std::string 自动管理内存
std::string name = "TVM Compiler";
std::string full = name + " v0.1";   // 用 + 号拼接！
// 自动管理内存，不需要 malloc/free
```

### 2.2 常用操作

```cpp
std::string s = "hello";

// 基本操作
s.length();               // 5 —— 长度（O(1)，不是 strlen 的 O(n)）
s.empty();                // false —— 是否为空
s[0];                     // 'h' —— 和数组一样索引
s.back();                 // 'o' —— 最后一个字符

// 拼接
s += " world";            // "hello world"
s = s + "!";              // "hello world!"

// 查找
s.find("world");          // 6 —— "world" 开始的位置
s.find("xyz");            // std::string::npos —— 没找到

// 子串
s.substr(0, 5);           // "hello" —— 从 0 开始取 5 个字符
s.substr(6);              // "world!" —— 从 6 开始到末尾

// 比较（直接用 ==，不像 C 需要 strcmp）
std::string a = "abc";
std::string b = "abd";
if (a == b) { }           // false
if (a < b)  { }           // true（字典序）
```

**核心认知**：`std::string` 内部自动管理内存（类似一个 `vector<char>`），你不再需要操心缓存区大小、`\0` 结尾、内存分配/释放。

---

## 三、`std::vector` —— 动态数组

### 3.1 为什么不用 C 数组？

```c
// C 的数组：大小固定，或者用 malloc
int nums1[10];                       // 大小编译时确定
int* nums2 = malloc(n * sizeof(int)); // 大小运行时确定，但要手动管理
// 问题：怎么知道 nums2 里实际有多少个有效元素？靠额外的变量
```

```cpp
// C++ 的 vector：动态扩容 + 内建长度
std::vector<int> nums = {1, 2, 3};
nums.push_back(4);         // 自动扩容
nums.size();               // 4 —— 不需要额外变量追踪长度
// 离开作用域自动释放内存
```

### 3.2 常用操作

```cpp
std::vector<int> v;

// 添加和删除
v.push_back(10);           // 在末尾添加
v.push_back(20);
v.pop_back();              // 删除末尾元素
v.insert(v.begin(), 5);    // 在开头插入 5 → [5, 10]

// 访问
v[0];                      // 5 —— 和数组一样索引（不检查越界）
v.at(0);                   // 5 —— 检查越界，越界时抛异常
v.front();                 // 5 —— 第一个元素
v.back();                  // 10 —— 最后一个元素

// 大小
v.size();                  // 2
v.empty();                 // false
v.capacity();              // 当前分配的内存能装多少个（≥ size()）

// 遍历
for (int x : v) {          // C++11 范围 for 循环
    std::cout << x << " ";
}

for (size_t i = 0; i < v.size(); i++) {  // 传统索引循环
    std::cout << v[i] << " ";
}

// 一次性构造
std::vector<int> va(10);       // 10 个元素，都是 0
std::vector<int> vb(10, 42);   // 10 个元素，都是 42
std::vector<int> vc = {1, 2, 3, 4, 5};  // 初始化列表
```

### 3.3 在 TVM 中

`std::vector` 在 TVM 中无处不在。形参列表、shape 数组、pass 列表、target 列表——到处都是 `std::vector`：

```cpp
// TVM 源码中的典型模式（简化）
std::vector<int> shape = {2, 3, 224, 224};
std::vector<Tensor> inputs;
inputs.push_back(A);
inputs.push_back(B);

// 遍历 shape
for (int dim : shape) {
    total *= dim;
}
```

---

## 四、`std::unordered_map` —— 哈希表

### 4.1 从 C 的手动哈希到 C++ 的 unordered_map

C 语言没有内置的哈希表。你或者用第三方库，或者自己实现：

```c
// 伪代码：C 语言手写词频统计
struct HashEntry {
    char* key;
    int value;
    struct HashEntry* next;  // 链表解决冲突
};
// 还需要写 hash 函数、insert、find、delete...
// 几十行起步
```

C++ 一行就行：

```cpp
std::unordered_map<std::string, int> freq;   // 键：string，值：int
```

### 4.2 常用操作

```cpp
std::unordered_map<std::string, int> dict;

// 插入和更新
dict["alice"] = 95;          // 插入或更新（如果键已存在就覆盖）
dict.insert({"bob", 87});    // 插入（如果键已存在则不覆盖）

// 访问
int score = dict["alice"];    // 如果键不存在，自动插入默认值 0！
int score2 = dict.at("alice");// 如果键不存在，抛异常

// 查找（不用自动插入）
auto it = dict.find("charlie");
if (it != dict.end()) {
    std::cout << it->second << std::endl;   // 找到了：it->first 是键, it->second 是值
} else {
    std::cout << "未找到" << std::endl;
}

// 遍历
for (const auto& [key, value] : dict) {     // C++17 结构化绑定
    std::cout << key << ": " << value << std::endl;
}

// 传统的遍历写法（C++11）
for (const auto& pair : dict) {
    std::cout << pair.first << ": " << pair.second << std::endl;
}

// 删除
dict.erase("alice");
```

### 4.3 `[]` 的陷阱

```cpp
std::unordered_map<std::string, int> m;
m["a"] = 1;

// 只是想检查 "b" 是否存在，但用了 []
if (m["b"] == 0) {           // 这一行会让 "b" 被自动插入，值为 0！
    std::cout << "不存在" << std::endl;
}
// 现在 m 里多了一个 "b": 0！m.size() 变成了 2
```

**教训**：想检查键是否存在，用 `find()` 或 `contains()`（C++20），不要用 `[]`。

---

## 五、`std::unordered_set` —— 去重和成员检测

```cpp
std::unordered_set<std::string> tags;

// 插入
tags.insert("gpu");
tags.insert("training");
tags.insert("gpu");        // 重复插入，set 不变

// 查找
if (tags.find("gpu") != tags.end()) {
    std::cout << "有 GPU 标签" << std::endl;
}

// 或 C++20
if (tags.contains("gpu")) {
    std::cout << "有 GPU 标签" << std::endl;
}

// 遍历
for (const auto& tag : tags) {
    std::cout << tag << std::endl;
}
```

在 TVM 中，`std::unordered_set` 被用于收集不重复的 target、算子名等。

---

## 六、`std::function` —— 可调用对象的"通用包装器"

### 6.1 函数指针的进化

在 C 语言中，用函数指针来传递"行为"：

```c
// C：函数指针
int add(int a, int b) { return a + b; }

int apply(int (*func)(int, int), int x, int y) {
    return func(x, y);
}

apply(add, 3, 5);  // 8
```

C 的函数指针只能指向**普通的 C 函数**。不能指向 λ 表达式（C++ 的特性），不能指向带状态的函数对象。

C++ 的 `std::function` 可以包装**任何可调用对象**：

```cpp
#include <functional>

// 包装普通函数
std::function<int(int, int)> f1 = add;

// 包装 lambda（匿名函数）
std::function<int(int, int)> f2 = [](int a, int b) {
    return a * b;
};

// 包装函数对象
struct Multiplier {
    int factor;
    int operator()(int a, int b) { return (a + b) * factor; }
};
std::function<int(int, int)> f3 = Multiplier{3};

// 使用
f1(3, 5);   // 8
f2(3, 5);   // 15
f3(3, 5);   // 24 —— (3+5)*3
```

### 6.2 Lambda（匿名函数）

C++ 的 lambda 让你可以在需要的地方**就地**写一个小函数：

```cpp
#include <algorithm>
#include <vector>

std::vector<int> nums = {3, 1, 4, 1, 5, 9, 2, 6};

// 用 lambda 按绝对值排序
std::sort(nums.begin(), nums.end(),
    [](int a, int b) {          // lambda: [捕获](参数) { 函数体 }
        return std::abs(a) < std::abs(b);
    }
);

// 用 lambda 找到第一个大于 3 的元素
auto it = std::find_if(nums.begin(), nums.end(),
    [](int x) { return x > 3; }
);
```

**Lambda 语法**：
- `[]`：捕获列表（从外部作用域"抓"哪些变量进来）
- `()`：参数列表（和普通函数一样）
- `{}`：函数体

```cpp
int threshold = 5;
auto big = [threshold](int x) { return x > threshold; };
//  [threshold] 表示把 threshold 的值"捕获"到 lambda 内部

big(10);  // true
big(3);   // false
```

### 6.3 在 TVM 中

TVM 大量使用 `std::function` 和 lambda 来表达"回调"和"自定义行为"：

```cpp
// TVM 源码中的典型模式（简化）
// te.compute 传递计算逻辑
tvm::te::compute(shape, [](const std::vector<Var>& indices) {
    return indices[0] + indices[1];   // lambda 作为计算函数
});

// pass 注册
transform::RegisterPass("my_pass", [](IRModule mod) {
    // ... 对 IR 做变换 ...
    return mod;
});
```

当你看到 `[](auto x) { ... }` 这样的语法时，就知道这定义了一个 lambda 函数。它在 TVM 中极其常见。

---

## 七、STL 算法入门

除了容器，STL 还提供了很多**算法**，它们操作在容器的迭代器上：

```cpp
#include <algorithm>
#include <vector>
#include <numeric>

std::vector<int> v = {3, 1, 4, 1, 5, 9, 2, 6};

// 排序
std::sort(v.begin(), v.end());           // {1, 1, 2, 3, 4, 5, 6, 9}

// 查找
auto it = std::find(v.begin(), v.end(), 5);
if (it != v.end()) { /* 找到了 */ }

// 计数
int ones = std::count(v.begin(), v.end(), 1);  // 2

// 最大值
auto max_it = std::max_element(v.begin(), v.end());
std::cout << *max_it << std::endl;             // 9

// 累加
int sum = std::accumulate(v.begin(), v.end(), 0);  // 31

// 遍历 + 执行操作（TVM 中非常常见）
std::for_each(v.begin(), v.end(),
    [](int& x) { x *= 2; }
);
// v 现在是 {2, 2, 4, 6, 8, 10, 12, 18}
```

---

## 八、动手：STL 容器综合练习

综合使用本课学的四个核心容器：

```cpp
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>

// 模拟一个简化的"TVM 算子注册表"
class OpRegistry {
 public:
    void RegisterOp(const std::string& name,
                    const std::vector<std::string>& inputs,
                    const std::vector<std::string>& outputs) {
        ops_.push_back({name, inputs, outputs});
        op_names_.insert(name);
    }

    bool HasOp(const std::string& name) const {
        return op_names_.find(name) != op_names_.end();
    }

    std::vector<std::string> GetAllOpNames() const {
        std::vector<std::string> names;
        for (const auto& op : ops_) {
            names.push_back(op.name);
        }
        return names;
    }

    void PrintAll() const {
        for (const auto& op : ops_) {
            std::cout << op.name << "(";
            for (size_t i = 0; i < op.inputs.size(); i++) {
                std::cout << op.inputs[i];
                if (i + 1 < op.inputs.size()) std::cout << ", ";
            }
            std::cout << ") -> (";
            for (size_t i = 0; i < op.outputs.size(); i++) {
                std::cout << op.outputs[i];
                if (i + 1 < op.outputs.size()) std::cout << ", ";
            }
            std::cout << ")" << std::endl;
        }
    }

 private:
    struct OpInfo {
        std::string name;
        std::vector<std::string> inputs;
        std::vector<std::string> outputs;
    };
    std::vector<OpInfo> ops_;               // 有序存储
    std::unordered_set<std::string> op_names_;  // 快速查找
};
```

---

## 九、本课练习

### 练习 1：词频统计（必做）

用 `std::unordered_map` 实现一个词频统计程序。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>

int main() {
    std::vector<std::string> words = {
        "tvm", "compiler", "tvm", "runtime", "compiler", "tvm"
    };

    std::unordered_map<std::string, int> freq;
    // TODO: 统计每个单词出现的次数

    // 打印结果：按出现次数从多到少排序
    // 提示：把 unordered_map 转成 vector<pair>，然后用 sort + lambda
    return 0;
}
```

### 练习 2：用 vector 和 algorithm 库（必做）

创建一个 `std::vector<int>`，插入 10 个随机数。然后用 STL 算法完成：
1. 排序
2. 去重（提示：`std::unique` + `erase`）
3. 计算所有元素的平均值（用 `std::accumulate`）
4. 找出最大元素和最小元素的位置（用 `std::minmax_element`）

### 练习 3：lambda 捕获练习（必做）

```cpp
int multiplier = 3;
std::vector<int> nums = {1, 2, 3, 4, 5};

// TODO: 用 std::transform 和 lambda，把 nums 中每个元素乘以 multiplier
//       结果存到另一个 vector 中
// 提示：
//   std::transform(nums.begin(), nums.end(), std::back_inserter(result),
//       [multiplier](int x) { return x * multiplier; });
```

### 练习 4：在 TVM 源码中统计 STL 容器使用频率（选做）

打开 `src/runtime/module.cc`（或其他任意 `src/` 下的 `.cc` 文件），数一数：
- `std::string` 出现了几次？
- `std::vector` 出现了几次？
- `std::unordered_map` 出现了几次？
- `std::function` 出现了几次？

再打开 `include/tvm/ir/expr.h`，同样统计。你会发现 STL 容器的身影无处不在。

---

## 十、C vs C++ 容器速查表

| 需求 | C 的做法 | C++ STL | 优势 |
|------|---------|---------|------|
| 动态数组 | `malloc` + 手动管理 | `std::vector<T>` | 自动扩容、自动释放 |
| 字符串 | `char[]` + `strcat/strcpy` | `std::string` | 自动内存、`+` 拼接 |
| 键值查找 | 手写哈希表 / 顺序搜索 | `std::unordered_map<K,V>` | O(1) 查找 |
| 去重/成员检测 | 手写集合 | `std::unordered_set<T>` | O(1) 检测 |
| 传递函数 | 函数指针 `int (*f)(int)` | `std::function<RT(Args...)>` | 可包装任何可调用对象 |
| 就地小函数 | 不支持 | Lambda `[](){}` | 减少样板代码 |
| 排序 | `qsort` + 自定义比较 | `std::sort` + lambda | 类型安全，更快 |

---

## 十一、本课要点回顾

1. `std::string` 自动管理内存，支持 `+` 拼接、`==` 比较、`.substr()`、`.find()` 等丰富操作
2. `std::vector<T>` 是动态数组——自动扩容、自动释放、内建 `.size()`，不需要手动 `malloc/free`
3. `std::unordered_map<K,V>` 是哈希表——O(1) 的键值查找；检查键存在用 `find()`，不要用 `[]`
4. `std::function` 是通用函数包装器，lambda `[](){}` 让你就地定义匿名函数——TVM 中大量使用 lambda 传递计算逻辑
5. STL 算法（`sort`、`find`、`count`、`for_each` 等）操作在迭代器上，与具体容器类型解耦
6. 在 TVM 源码中，每打开一个文件几乎都能看到 `std::string`、`std::vector`、`std::unordered_map` 的组合

---

## 十二、阅读材料

- [cppreference: std::string](https://en.cppreference.com/w/cpp/string/basic_string)
- [cppreference: std::vector](https://en.cppreference.com/w/cpp/container/vector)
- [cppreference: std::unordered_map](https://en.cppreference.com/w/cpp/container/unordered_map)
- [cppreference: lambda expression](https://en.cppreference.com/w/cpp/language/lambda)
- 打开 `src/runtime/module.cc`，从头到尾浏览一遍，标记出每个 STL 类型的出现位置
- 打开 `include/tvm/ir/expr.h`，找到所有 `std::vector` 和 `std::string` 的使用

---

*下一课预告：你已经学会了 C++ 的核心语法和 STL 容器，现在你有能力真正走进 TVM 的 C++ 源码了。下一课开始，我们进入编译器原理基础——理解什么是 IR（中间表示）、什么是 Pass、什么是数据流图。*
