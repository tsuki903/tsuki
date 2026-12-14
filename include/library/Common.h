#pragma once
// ============================================================================
//  Common.h  --  公共常量、日期类型、控制台输入输出工具
//  面向对象程序设计（C++）  项目：图书馆借阅管理系统
// ============================================================================
#include <string>
#include <vector>
#include <iostream>

namespace lib {

// ---------------------------------------------------------------- 业务常量
// 借阅额度与借期（学生 / 教师不同，体现“不同角色有不同属性”的抽象）
const int kStudentMaxBorrow = 5;    // 学生最多同时借 5 本
const int kTeacherMaxBorrow = 10;   // 教师最多同时借 10 本
const int kStudentBorrowDays = 30;  // 学生借期 30 天
const int kTeacherBorrowDays = 60;  // 教师借期 60 天

// 数据文件中的字段分隔符（竖线）。录入时禁止字段本身包含 '|'
const char kFieldSep = '|';
// 借阅记录中“未归还”的占位符
const std::string kNotReturned = "-";

// ---------------------------------------------------------------- 日期类型
// 用一个值类型封装“年-月-日”，避免直接把 time_t 暴露给业务层。
// 内部统一换算成“公元 1 年以来的天数”，加减天数就是整数运算。
class Date {
public:
    Date();                              // 默认构造：公元 1970-01-01
    Date(int y, int m, int d);

    int year() const { return y_; }
    int month() const { return m_; }
    int day() const { return d_; }

    static Date today();                                   // 取系统当前日期
    static bool parse(const std::string& s, Date& out);    // "2026-11-01" -> Date
    std::string toString() const;                          // Date -> "2026-11-01"

    Date addDays(int n) const;                             // 往后推 n 天
    long long toDays() const;                              // 换算为天数（可比较）
    static Date fromDays(long long days);

    bool operator<(const Date& rhs) const { return toDays() < rhs.toDays(); }
    bool operator==(const Date& rhs) const { return toDays() == rhs.toDays(); }
    bool operator<=(const Date& rhs) const { return toDays() <= rhs.toDays(); }

private:
    int y_, m_, d_;
};

std::ostream& operator<<(std::ostream& os, const Date& d);

// ---------------------------------------------------------------- 控制台工具
void initConsole();                      // 设置 UTF-8 代码页、隐藏光标闪烁等
void clearScreen();
void pauseScreen();

// 读一行文本；去掉首尾空白。allowEmpty=false 时空白会重新询问。
std::string readLine(const std::string& prompt, bool allowEmpty = false);
// 读一个整数，必须在 [lo, hi] 内；输入非法（如 abc）不会崩，会重新询问
int readInt(const std::string& prompt, int lo, int hi);
// 读一个实数（价格），必须 >= 0
double readDouble(const std::string& prompt);
// 读 y/n
bool readYesNo(const std::string& prompt);
// 读一个日期，格式 yyyy-mm-dd，非法会重新询问
Date readDate(const std::string& prompt);

// ---------------------------------------------------------------- 字符串工具
std::string trim(const std::string& s);
std::string repeat(char c, int n);
bool containsSep(const std::string& s);  // 是否包含字段分隔符 '|'
// 按显示宽度做简单填充（中文字符按 2 列估算），用于对齐表格
std::string padRight(const std::string& s, int width);
std::string padLeft(const std::string& s, int width);
int displayWidth(const std::string& s);
// 按分隔符切分一行文本（保留空字段，便于按位置取值）
std::vector<std::string> splitFields(const std::string& line);
// 把字符串里的分隔符和换行替换成空格，保证落盘后一行仍然只有一个记录
std::string safeField(const std::string& s);
// 把 double 格式化成两位小数的字符串
std::string formatMoney(double v);

// 校验 ISBN：只接受 10 位或 13 位数字（13 位需通过模 10 校验位验证）
bool isValidIsbn(const std::string& isbn);

} // namespace lib
