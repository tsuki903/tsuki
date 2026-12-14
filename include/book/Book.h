#pragma once
// ============================================================================
//  Book.h  --  一般图书（Resource 的派生类）
//  对应实验一「图书类」的数据成员要求：名称、ISBN、出版社、价格、页数、在馆状态
// ============================================================================
#include <string>

#include "book/Resource.h"

namespace lib {

class Book : public Resource {
public:
    Book(const std::string& isbn,
         const std::string& title,
         const std::string& publisher,
         double price,
         int total,
         const std::string& author,
         int pages,
         const char* intro = "");

    const std::string& author() const { return author_; }
    int pages() const { return pages_; }
    void setAuthor(const std::string& v) { author_ = v; }
    void setPages(int v) { pages_ = (v > 0) ? v : pages_; }

    // 覆盖基类的纯虚接口
    std::string typeName() const override { return "一般图书"; }
    void showInfo(std::ostream& os) const override;
    std::string serialize() const override;

private:
    std::string author_;
    int pages_;
};

} // namespace lib
