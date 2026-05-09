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