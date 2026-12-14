// ============================================================================
//  main.cpp  --  程序入口
//  面向对象程序设计（C++）综合项目：图书馆借阅管理系统
//
//  工程结构（对应实验一“多文件组织”要求，按模块分目录）：
//    include/book/     资源与图书体系（Resource / Book / Magazine / EBook）
//    include/reader/   借阅人体系与借阅流水（Reader / Student / Teacher / BorrowRecord）
//    include/library/  系统核心与外壳（Common / Library / ConsoleApp）
//    src/              与 include/ 同构的实现文件，main.cpp 单独放在 src/ 根下，
//                      只负责创建 ConsoleApp 对象并启动，不写任何业务逻辑
//
//  对应实验要求的落点：
//    实验一 类与对象      —— Resource 的构造/拷贝/赋值/析构（三法则）、ISBN 合法性校验
//    实验二 组合/依赖     —— Library 组合 vector 容器；Reader::borrow(Resource&) 依赖
//    实验三 继承与派生    —— Resource -> Book/Magazine/EBook；Reader -> Student/Teacher
//    实验四 多态与虚函数  —— 纯虚 showInfo/canBorrow，虚析构，基类指针调用
//    实验五 模板与 vector —— vector<Resource*> / vector<Reader*> 的增删遍历
//    实验六 输入输出流    —— fstream 读写三个数据文件，重启后完整恢复
// ============================================================================
#include <exception>
#include <iostream>

#include "library/Common.h"
#include "library/ConsoleApp.h"

int main() {
    lib::initConsole();   // 把控制台代码页切到 UTF-8，避免中文乱码

    try {
        lib::ConsoleApp app("data");
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "程序运行出现异常：" << e.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "程序运行出现未知异常。\n";
        return 1;
    }
    return 0;
}
