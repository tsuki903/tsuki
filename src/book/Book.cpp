#include "book/Book.h"

#include <sstream>

namespace lib {

Book::Book(const std::string& isbn,
           const std::string& title,
           const std::string& publisher,
           double price,
           int total,
           const std::string& author,
           int pages,
           const char* intro)
    : Resource(isbn, title, publisher, price, total, intro),
      author_(author),
      pages_(pages > 0 ? pages : 0) {}

void Book::showInfo(std::ostream& os) const {
    printBaseRow(os);
    os << padRight(author_, 14) << " "
       << padLeft(std::to_string(pages_), 5) << " 页\n";
}

std::string Book::serialize() const {
    std::ostringstream oss;
    oss << "图书" << kFieldSep
        << serializeBase() << kFieldSep
        << safeField(author_) << kFieldSep
        << pages_ << kFieldSep
        << safeField(intro());
    return oss.str();
}

} // namespace lib
