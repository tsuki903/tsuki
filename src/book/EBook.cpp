#include "book/EBook.h"

#include <sstream>

namespace lib {

// 电子资源没有藏量：total / available 一律传 0，
// 借阅动作由重写后的 takeOne()/giveOne() 空实现兜住，不会真的扣库存。
EBook::EBook(const std::string& isbn,
             const std::string& title,
             const std::string& publisher,
             double price,
             const std::string& format,
             double sizeMb,
             const char* intro)
    : Resource(isbn, title, publisher, price, 0, intro),
      format_(format),
      sizeMb_(sizeMb > 0 ? sizeMb : 0.0) {}

void EBook::showInfo(std::ostream& os) const {
    // 电子资源单独排版：藏量/可借两列用「不限」表示，避免出现 0/0 引起误解
    os << padRight(isbn(), 15) << " "
       << padRight(title(), 24) << " "
       << padRight(typeName(), 10) << " "
       << padRight(publisher(), 16) << " "
       << padLeft(formatMoney(price()), 8) << " "
       << padLeft("不限", 4) << " "
       << padLeft("不限", 4) << " "
       << padRight(format_, 8) << " "
       << padLeft(formatMoney(sizeMb_), 6) << " MB 在线资源\n";
}

std::string EBook::serialize() const {
    std::ostringstream oss;
    oss << "电子" << kFieldSep
        << serializeBase() << kFieldSep
        << safeField(format_) << kFieldSep
        << formatMoney(sizeMb_) << kFieldSep
        << safeField(intro());
    return oss.str();
}

} // namespace lib
