#pragma once
// ============================================================================
//  Reader.h  --  借阅人抽象基类
//  对应实验二「依赖关系」：Reader::borrow(Resource& res, ...) 的形参是另一个
//  类的对象引用，Reader 依赖 Resource，且这种依赖会同时改变双方的状态。
// ============================================================================
#include <iostream>
#include <string>
#include <vector>

#include "library/Common.h"

namespace lib {

class Resource;
class BorrowRecord;

// 借书结果：把“为什么失败”告诉调用方，便于界面给出具体提示
enum class BorrowResult {
    Ok,
    ResourceNotFound,   // 资源不存在
    NotAvailable,       // 副本已全部借出
    LimitReached,       // 已达个人借阅上限
    Duplicate           // 该书本人已借且未还
};

class Reader {
public:
    Reader(const std::string& id,
           const std::string& name,
           const std::string& dept,
           const std::string& password);
    virtual ~Reader();

    // -------- 基本属性 --------
    const std::string& id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& dept() const { return dept_; }
    const std::string& password() const { return password_; }
    void setName(const std::string& v) { name_ = v; }
    void setDept(const std::string& v) { dept_ = v; }
    void setPassword(const std::string& v) { password_ = v; }

    // -------- 已借书目（实验二要求：抽象出“当前借了多少本书”） --------
    const std::vector<std::string>& borrowedIsbns() const { return borrowed_; }
    int borrowedCount() const { return static_cast<int>(borrowed_.size()); }
    bool hasBorrowed(const std::string& isbn) const;
    bool isFull() const { return borrowedCount() >= maxBorrow(); }
    int remainingQuota() const { return maxBorrow() - borrowedCount(); }

    // -------- 依赖关系核心：借书 / 还书 --------
    // 参数是 Resource 的对象引用，函数体会读取并改变该资源的库存状态，
    // 同时改变自己的已借清单——这就是“A 使用了 B”的依赖关系。
    BorrowResult borrow(Resource& res, const Date& today, BorrowRecord& outRecord);
    bool giveBack(Resource& res);

    // 仅用于“从文件恢复”时重建已借清单（正常借书请走 borrow）
    void restoreBorrowedIsbn(const std::string& isbn) { borrowed_.push_back(isbn); }

    // -------- 多态接口 --------
    virtual std::string typeName() const = 0;
    virtual int maxBorrow() const = 0;
    virtual int borrowDays() const = 0;
    virtual void showInfo(std::ostream& os) const;      // 基类实现公共列
    virtual std::string serialize() const = 0;

    // 从文件一行恢复出正确的派生类（学生 / 教师）
    static Reader* fromLine(const std::string& line);

    static void printTableHeader(std::ostream& os);

    bool operator==(const Reader& rhs) const { return id_ == rhs.id_; }

protected:
    // 供派生类 serialize 复用：类型标签 | id | name | dept | password
    std::string serializeBase() const;
    void printBaseRow(std::ostream& os) const;

private:
    std::string id_;
    std::string name_;
    std::string dept_;
    std::string password_;
    std::vector<std::string> borrowed_;   // 当前在借的 ISBN 列表
};

std::ostream& operator<<(std::ostream& os, const Reader& r);

} // namespace lib
