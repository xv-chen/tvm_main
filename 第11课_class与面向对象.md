# 第 11 课 · class、public/private、构造/析构

> 学习时间：1-2 小时
> 前置要求：会 C 语言（struct、指针、malloc/free）

---

## 一、为什么学 C++ ？

你已经学完了 Python 速通单元，能看懂 TVM 上层的 Python 代码了。

但每当你追踪一个 Python 函数调用到底层，最终都会撞到 C++ 代码。TVM 的核心——编译器、IR、代码生成、运行时——全部是 C++ 写的。

```
Python 层（你已学会）          C++ 层（本单元目标）
─────────────────────────────────────────────────────
tvm.te.compute()      →       src/te/ 下的 C++ 算子构建
tvm.ir.IRModule       →       include/tvm/ir/ 下的 IR 定义
tvm.transform         →       src/ir/transforms/ 下的 Pass
tvm.runtime.Module    →       src/runtime/ 下的运行时
```

**本单元的目标不是"用 C++ 写新功能"，而是"能读懂 TVM 的 C++ 源码"。** 你会 C 语言，C++ 就是在 C 的基础上加了几块积木。我们从第一块开始。

---

## 二、从 C 的 struct 到 C++ 的 class

### 2.1 C 的 struct：数据 + 外部函数

在 C 语言中，你定义一个结构体，然后写操作它的函数：

```c
// point.h
struct Point {
    int x;
    int y;
};

void point_init(struct Point* p, int x, int y);
void point_move(struct Point* p, int dx, int dy);
double point_distance(struct Point* p);
```

```c
// point.c
#include <math.h>
#include "point.h"

void point_init(struct Point* p, int x, int y) {
    p->x = x;
    p->y = y;
}

void point_move(struct Point* p, int dx, int dy) {
    p->x += dx;
    p->y += dy;
}

double point_distance(struct Point* p) {
    return sqrt(p->x * p->x + p->y * p->y);
}
```

使用时：

```c
struct Point p;
point_init(&p, 3, 4);
point_move(&p, 1, -1);
printf("距离: %f\n", point_distance(&p));
```

**问题：数据和操作分离。** `Point` 的定义在 `.h` 里，操作它的函数在 `.c` 里，使用时需要在两者之间来回跳。

### 2.2 C++ 的 class：数据 + 方法打包在一起

C++ 把结构体定义和操作它的函数**放在一起**：

```cpp
// point.cpp —— C++ 版本
#include <cmath>

class Point {
 public:                   // 公有接口
    // 构造函数（相当于 point_init）
    Point(int x, int y) {
        x_ = x;
        y_ = y;
    }

    // 成员函数（相当于 point_move）
    void Move(int dx, int dy) {
        x_ += dx;
        y_ += dy;
    }

    double Distance() {
        return std::sqrt(x_ * x_ + y_ * y_);
    }

 private:                  // 私有数据
    int x_;
    int y_;
};
```

使用时：

```cpp
Point p(3, 4);            // 构造（自动调用构造函数）
p.Move(1, -1);            // 调用成员函数
printf("距离: %f\n", p.Distance());
```

对比一下 C 和 C++ 的对应关系：

| 概念 | C | C++ |
|------|---|-----|
| 数据类型 | `struct Point` | `class Point` |
| 初始化 | `point_init(&p, 3, 4)` | `Point p(3, 4)` —— 构造函数自动调用 |
| 方法调用 | `point_move(&p, 1, -1)` | `p.Move(1, -1)` —— 用 `.` 调用成员函数 |
| 数据隐藏 | 靠注释"请勿直接访问" | `private:` 让编译器强制执行 |

**核心差异：`p.Move(1, -1)` 这种写法叫"向对象发消息"——数据和方法绑定在同一个对象上。** 这在 TVM 中无处不在：`module.Load()`、`expr.Accept(visitor)`、`pass.Apply(ir_module)` 全都是这种模式。

---

## 三、访问控制：public 和 private

### 3.1 C 语言中的"君子协定"

```c
struct BankAccount {
    double balance;   // 注释写"请用 deposit/withdraw，别直接改"
};

// 但任何人都可以直接写：
account.balance = 999999.0;  // 编译通过，毫无阻拦
```

### 3.2 C++ 的访问控制：编译器强制执行

```cpp
class BankAccount {
 public:
    BankAccount(double initial) {
        balance_ = initial;
    }

    void Deposit(double amount) {
        if (amount > 0) {
            balance_ += amount;
        }
    }

    double GetBalance() {
        return balance_;
    }

 private:
    double balance_;    // 外部代码无法直接访问
};
```

```cpp
BankAccount acc(100.0);
acc.Deposit(50.0);           // 可以：Deposit 是 public
printf("%f\n", acc.GetBalance());  // 可以：GetBalance 是 public
// acc.balance_ = 999.0;     // 编译错误！balance_ 是 private
```

**三种访问级别**：

| 关键字 | 含义 | 谁能访问 |
|--------|------|---------|
| `public` | 公开接口 | 任何代码 |
| `private` | 内部实现 | 只有本类的成员函数 |
| `protected` | 子类可见 | 本类和子类（下一课讲） |

在 TVM 源码中，大量类以 `public` 开头暴露接口，`private` 收尾隐藏实现细节。打开 `include/tvm/ir/expr.h`，你会看到这种结构反复出现。

### 3.3 struct 和 class 的区别

在 C++ 中，`struct` 和 `class` 几乎一样——唯一区别是**默认访问权限**：

```cpp
struct Point {       // 等价于 class Point { public:
    int x;           // struct 中默认是 public
    int y;
};

class Point {        // class 中默认是 private
    int x;           // 外部不能直接访问
    int y;
};
```

TVM 源码中两者都用：纯数据聚合用 `struct`，有复杂行为用 `class`。这和 C 的直觉一致。

---

## 四、构造函数

### 4.1 为什么需要构造函数

C 语言中，每次创建结构体都要手动初始化：

```c
struct Point p;
p.x = 3;           // 忘了这行？x 是随机值
p.y = 4;
```

C++ 的构造函数**保证对象创建时一定被调用，不可能"忘记初始化"**：

```cpp
class Point {
 public:
    Point(int x, int y) {  // 构造函数：和类同名，没有返回类型
        x_ = x;
        y_ = y;
    }
 private:
    int x_;
    int y_;
};

Point p(3, 4);   // 自动调用构造函数，x_ 和 y_ 一定被赋值
Point q;         // 编译错误！没有默认构造函数，必须传参数
```

### 4.2 构造函数重载：多种初始化方式

C++ 允许同一个名字定义多个函数，只要参数列表不同——这叫**函数重载**：

```cpp
class Point {
 public:
    Point() {           // 默认构造函数：没有参数
        x_ = 0;
        y_ = 0;
    }
    Point(int x, int y) {  // 带参数的构造函数
        x_ = x;
        y_ = y;
    }
 private:
    int x_, y_;
};

Point p1;           // 调用默认构造 → (0, 0)
Point p2(3, 4);     // 调用带参构造 → (3, 4)
```

### 4.3 成员初始化列表（推荐写法）

上面的构造函数写法可以，但 C++ 有更高效的写法——**初始化列表**：

```cpp
class Point {
 public:
    Point() : x_(0), y_(0) { }        // 初始化列表：成员变量(初始值)
    Point(int x, int y) : x_(x), y_(y) { }
 private:
    int x_, y_;
};
```

`:` 后面 `x_(0), y_(0)` 叫初始化列表。它直接在内存中初始化成员变量，比先构造再赋值的效率高。

**在 TVM 源码中，初始化列表是标配。** 打开任何 TVM 头文件，你会看到大量这种模式：

```cpp
// include/tvm/ir/expr.h 的真实代码（简化）
class BaseExprNode : public ffi::Object {
 public:
    mutable Span span;     // 成员变量声明
    // ...
};
```

---

## 五、析构函数

### 5.1 C 语言的资源管理痛点

```c
void process_file() {
    FILE* f = fopen("data.txt", "r");
    // ... 使用 f ...
    // 如果这里有 return 或出错，很容易忘记 fclose(f)
    fclose(f);
}
```

### 5.2 析构函数：对象销毁时自动调用

```cpp
class File {
 public:
    File(const char* path) {
        f_ = fopen(path, "r");
    }

    ~File() {               // 析构函数：~类名，没有参数，没有返回值
        if (f_) fclose(f_);  // 对象销毁时自动关闭文件
    }

 private:
    FILE* f_;
};

void process_file() {
    File f("data.txt");    // 构造：打开文件
    // ... 使用 f ...
    // 无论函数怎么退出（正常结束、return、异常），~File() 都会被调用
}   // f 在这里销毁，自动调用 fclose
```

**这是 C++ 最重要的特性之一——RAII（Resource Acquisition Is Initialization，资源获取即初始化）。** 它意味着：**资源的生命周期绑定到对象的生命周期**。

在 TVM 中，`ObjectPtr`（智能指针）就依赖析构函数来管理引用计数——对象销毁时自动减引用计数，计数归零时释放内存。

```cpp
// TVM 源码中析构函数的真实用法（简化）
~ModuleNode() {
    // 释放模块相关的资源
}
```

---

## 六、成员函数与 const

### 6.1 只读成员函数

有些成员函数只读取数据、不修改任何东西：

```cpp
class Point {
 public:
    double Distance() {          // 这个函数不修改任何成员
        return std::sqrt(x_ * x_ + y_ * y_);
    }

    void Move(int dx, int dy) {  // 这个函数会修改成员
        x_ += dx;
        y_ += dy;
    }
};
```

C++ 允许你用 `const` 标记只读函数，让编译器帮你检查：

```cpp
class Point {
 public:
    double Distance() const {    // const 表示"不会修改对象"
        return std::sqrt(x_ * x_ + y_ * y_);
    }

    void Move(int dx, int dy) {
        x_ += dx;
        y_ += dy;
    }
};

const Point p(3, 4);     // 常量对象
p.Distance();            // OK：Distance 是 const 函数
// p.Move(1, 2);         // 编译错误！Move 不是 const，不能修改常量对象
```

`函数后 + const` 在 TVM 源码里非常常见。当你看到类似这样的代码：

```cpp
virtual void VisitExpr_(const VarNode* op) override;  // const VarNode* 表示不能修改
```

其中 `const VarNode*` 表示指针指向的对象不能被修改——你之前在 C 里已经见过 `const` 的这种用法。

---

## 七、动手：把 C 的 struct 改写成 C++ class

### C 版本

```c
// c_version.c
#include <stdio.h>
#include <string.h>

struct Student {
    char name[32];
    int score;
};

void student_init(struct Student* s, const char* name, int score) {
    strncpy(s->name, name, 31);
    s->name[31] = '\0';
    s->score = score;
}

void student_print(const struct Student* s) {
    printf("%s: %d\n", s->name, s->score);
}

int student_is_pass(const struct Student* s) {
    return s->score >= 60;
}

int main() {
    struct Student s;
    student_init(&s, "Alice", 85);
    student_print(&s);                   // Alice: 85
    printf("%s\n", student_is_pass(&s) ? "及格" : "不及格");
    return 0;
}
```

### C++ 版本

```cpp
// cpp_version.cpp
#include <iostream>
#include <string>

class Student {
 public:
    Student(const std::string& name, int score)
        : name_(name), score_(score) { }

    void Print() const {
        std::cout << name_ << ": " << score_ << std::endl;
    }

    bool IsPass() const {
        return score_ >= 60;
    }

 private:
    std::string name_;    // std::string 自动管理内存，不需要 strncpy
    int score_;
};

int main() {
    Student s("Alice", 85);
    s.Print();
    std::cout << (s.IsPass() ? "及格" : "不及格") << std::endl;
    return 0;
}
```

逐项对比：

| C | C++ | 说明 |
|----|-----|------|
| `struct Student` | `class Student` | 数据和操作打包 |
| `student_init(&s, ...)` | `Student(...)` —— 构造函数 | 初始化时机由编译器保证 |
| `student_print(&s)` | `s.Print()` | 函数绑定在对象上 |
| `student_is_pass(&s)` | `s.IsPass()` | 同上 |
| `char name[32]` | `std::string name_` | 不再操心内存 |
| `const struct Student*` | `const` 在函数后 | 标记只读语义 |

---

## 八、TVM 中的真实例子

打开 `include/tvm/ir/expr.h`（约 50 行），看 TVM 如何用 class 组织 IR 节点：

```cpp
// 简化自 include/tvm/ir/expr.h
namespace tvm {

// 表达式节点（基类）
class BaseExprNode : public ffi::Object {   // public 继承（下一课讲）
 public:
    mutable Span span;       // 源代码位置信息（public 可见）
    // ...
};

// 表达式的引用封装（值类型）
class BaseExpr : public ffi::ObjectRef {
 public:
    // TVM 自定义的宏，用来定义便捷方法
    TVM_FFI_DEFINE_OBJECT_REF_METHODS_NULLABLE(BaseExpr, ffi::ObjectRef, BaseExprNode);
};

}  // namespace tvm
```

现在你可能不熟悉 `ffi::Object`、`TVM_FFI_DEFINE_OBJECT_REF_METHODS_NULLABLE` 这些 TVM 自定义的东西——没关系。你现在要识别的是：**这是一个 class，有 public 区域，有成员变量，有构造函数（通过宏定义）。** 这堂课学的概念已经让你能"认出"这些结构了。

---

## 九、本课练习

### 练习 1：把 C 的 struct Point 改写成 C++ class（必做）

将下面的 C 代码改写为 C++：

```c
struct Point {
    int x, y;
};

void point_init(struct Point* p, int x, int y) {
    p->x = x; p->y = y;
}

void point_translate(struct Point* p, int dx, int dy) {
    p->x += dx; p->y += dy;
}

int point_manhattan(const struct Point* p) {
    return abs(p->x) + abs(p->y);
}
```

要求：
- 用 `class Point` 而不是 `struct`
- `private` 成员变量，`public` 成员函数
- 构造函数使用初始化列表
- `Manhattan()` 方法标记为 `const`
- 写一个 `main()` 测试你的类

### 练习 2：构造函数重载（必做）

为 `Point` 类添加一个**默认构造函数**（无参数，初始化为 (0, 0)），和一个带两个 `int` 参数的构造函数。测试两种构造方式。

### 练习 3：写一个带析构函数的 Logger 类（必做）

```cpp
#include <iostream>
#include <string>

class Logger {
 public:
    Logger(const std::string& name);
    ~Logger();              // 析构时打印 "{name} 结束"
    void Log(const std::string& msg);
};
```

实现这三个函数，然后在 `main()` 中测试：
1. 创建 Logger 对象
2. 调用几次 Log
3. 观察析构函数是否自动执行（对象离开作用域时）

### 练习 4：在 TVM 源码中找 class 定义（选做）

打开 `include/tvm/ir/expr.h`，找到以下元素：
- 至少 3 个不同的 class 定义
- 至少 2 个 `public:` 区域
- 至少 1 个构造函数（可能以宏的形式出现）

然后在 `include/tvm/ir/type.h` 中找同样的模式。你能发现 TVM 组织 IR 节点的一贯风格吗？

---

## 十、本课要点回顾

1. C++ 的 `class` 把数据和操作打包在一起——成员函数通过 `.` 调用（如 `p.Move(1, -1)`）
2. `public` 成员可以被外部访问，`private` 成员只能被本类的成员函数访问——编译器强制执行
3. 构造函数（与类同名，无返回类型）保证对象创建时一定被调用；析构函数（`~类名`）保证对象销毁时一定被调用
4. 函数后加 `const` 表示"这个成员函数不修改对象"——类似 C 的 `const` 参数语义
5. RAII（资源获取即初始化）是 C++ 的核心设计理念——把资源的生命周期绑定到对象的生命周期上

---

## 十一、阅读材料

- [C++ 官方教程：Classes (I)](https://cplusplus.com/doc/tutorial/classes/) —— 重点看构造函数和析构函数部分
- 打开 `include/tvm/ir/expr.h`，试着找：class 定义、public/private、构造函数。标记本课学到的概念各出现了一次
- [cppreference: 构造函数](https://en.cppreference.com/w/cpp/language/constructor)

---

*下一课预告：既然 C++ 的 class 和 C 的 struct 都可以被继承，那"继承"到底做了什么？TVM 中 IR 节点之间的关系就是一个大型的继承树——下一课我们学继承、虚函数、多态。*
