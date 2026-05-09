#include <iostream>
#include <string>
using namespace std;
class Logger {
 public:
    Logger(const std::string& name)
    {
        cout << name << " 开始" << endl;
    }
    ~Logger()
    {
        cout << "end" << endl;
    }             // 析构时打印 "{name} 结束"
    void Log(const std::string& msg)
    {
        cout << msg << endl;
    }
};
int main()
{
    Logger test1("Test1");
    test1.Log("这是 Test1 的日志");
    test1.Log("这是 Test1 的第二条日志");
    Logger test2("Test2");
    test2.Log("这是 Test2 的日志");
}