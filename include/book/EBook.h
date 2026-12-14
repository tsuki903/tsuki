#pragma once
// ============================================================================
//  EBook.h  --  电子资源（Resource 的派生类）
//  与其他资源的关键差别：没有「藏量」概念，可无限并发借阅，也不存在逾期归还。
//  这正是基类把 canBorrow()/takeOne()/hasDueDate() 设计成虚函数的理由——
//  同一句调用 res->canBorrow()，纸质书和电子资源给出完全不同的行为。
// ============================================================================
#include <string>

#include "book/Resource.h"

namespace lib {

class EBook : public Resource {
public:
    EBook(const std::string& isbn,
          const std::string& title,
          const std::string& publisher,
          double price,
          const std::string& format,    // 文件格式：PDF / EPUB / MOBI
          double sizeMb,                // 文件大小（MB）
          const char* intro = "");

    const std::string& format() const { return format_; }
    double sizeMb() const { return sizeMb_; }

    // ---- 改写基类的库存动作：电子资源不占库存、不产生逾期 ----
    bool canBorrow() const override { return true; }
    void takeOne() override {}      // 不扣减可借数
    void giveOne() override {}      // 不需要归还库存
    bool hasDueDate() const override { return false; }
    bool supportsCopies() const override { return false; }

    std::string typeName() const override { return "电子资源"; }
    void showInfo(std::ostream& os) const override;
    std::string serialize() const override;

private:
    std::string format_;
    double sizeMb_;
};

} // namespace lib
