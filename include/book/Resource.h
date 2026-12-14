#pragma once
// ============================================================================
//  Resource.h  --  图书资源抽象基类（继承与派生的根）
//  对应实验三「继承与派生」、实验四「多态性与虚函数」、实验一「类与对象」
// ============================================================================
#include <iostream>
#include <string>
#include <vector>

#include "library/Common.h"

namespace lib {

// ---------------------------------------------------------------------------
//  Resource：所有馆藏资源的公共抽象。
//
//  * 抽象类：showInfo() / typeName() / serialize() 为纯虚函数，
//    Resource 不能被直接实例化，只能通过派生类出现。
//  * 虚析构：用 Resource* 管理派生类对象并 delete 时，
//    派生类的析构函数也能被正确调用（否则派生部分内存泄漏）。
//  * 三法则：intro_ 是手工管理的内存（char*），因此必须同时自定义
//    析构函数、拷贝构造函数、拷贝赋值运算符，否则浅拷贝会导致重复释放。
// ---------------------------------------------------------------------------
class Resource {
public:
    Resource(const std::string& isbn,
             const std::string& title,
             const std::string& publisher,
             double price,
             int total,
             const char* intro = "");
    Resource(const Resource& other);                 // 三法则之一：拷贝构造（深拷贝）
    Resource& operator=(const Resource& other);      // 三法则之二：赋值（深拷贝 + 自赋值保护）
    Resource(Resource&& other) noexcept;             // 五法则：移动构造
    Resource& operator=(Resource&& other) noexcept;  // 五法则：移动赋值
    virtual ~Resource();                             // 三法则之三：虚析构

    // ---------------- 属性读取 ----------------
    const std::string& isbn() const { return isbn_; }
    const std::string& title() const { return title_; }
    const std::string& publisher() const { return publisher_; }
    double price() const { return price_; }
    int total() const { return total_; }
    int available() const { return available_; }
    const char* intro() const { return intro_ ? intro_ : ""; }
    int borrowedCopies() const { return total_ - available_; }

    // ---------------- 属性修改 ----------------
    void setTitle(const std::string& v) { title_ = v; }
    void setPublisher(const std::string& v) { publisher_ = v; }
    void setPrice(double v) { price_ = v; }
    void setIntro(const char* v);
    bool increaseCopies(int n);   // 增加藏量，返回是否成功
    bool decreaseCopies(int n);   // 减少藏量（不能减到低于已借出的数量）

    // ---------------- 库存动作（多态） ----------------
    virtual bool canBorrow() const;    // 当前是否还有可借副本
    virtual void takeOne();            // 借出：可借数 -1
    virtual void giveOne();            // 归还：可借数 +1
    virtual bool hasDueDate() const;   // 是否受借期约束（电子资源不受）
    virtual bool supportsCopies() const;  // 是否需要维护“藏量”（电子资源不需要）

    // ---------------- 纯虚接口：由派生类给出各自的实现 ----------------
    virtual std::string typeName() const = 0;                 // "一般图书" / "杂志" / "电子资源"
    virtual void showInfo(std::ostream& os) const = 0;        // 按类型输出各自的字段
    virtual std::string serialize() const = 0;                // 落盘：类型标签 + 全部字段

    // 输出与 showInfo 对齐的表头
    static void printTableHeader(std::ostream& os);

    // ---------------- 静态工厂：从文件的一行恢复出正确的派生类对象 ----------------
    // 这是实验六思考题「如何既保存基类对象又保存派生类对象」的答案：
    // 每行首字段写类型标签，读取时按标签 new 出对应派生类，再存进 vector<Resource*>。
    static Resource* fromLine(const std::string& line);

    // 操作符重载：按 ISBN 判等；用 << 输出等同于 showInfo
    bool operator==(const Resource& rhs) const { return isbn_ == rhs.isbn_; }
    bool operator!=(const Resource& rhs) const { return !(*this == rhs); }

protected:
    // 派生类 serialize 时复用：拼类型标签 + 基类字段
    std::string serializeBase() const;
    // 派生类 showInfo 时复用：输出基类那几列（ISBN ~ 可借）
    void printBaseRow(std::ostream& os) const;

private:
    // 仅在从文件恢复时使用：把可借数直接还原成文件里记录的值
    void applyAvailability(int n);

    std::string isbn_;
    std::string title_;
    std::string publisher_;
    double price_;
    int total_;
    int available_;
    char* intro_;   // 手工管理的动态内存，用于演示三法则
};

std::ostream& operator<<(std::ostream& os, const Resource& r);

} // namespace lib
