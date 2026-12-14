#include "book/Magazine.h"

#include <sstream>

namespace lib {

Magazine::Magazine(const std::string& isbn,
                   const std::string& title,
                   const std::string& publisher,
                   double price,
                   int total,
                   const std::string& issue,
                   const std::string& cycle,
                   const char* intro)
    : Resource(isbn, title, publisher, price, total, intro),
      issue_(issue),
      cycle_(cycle) {}

void Magazine::showInfo(std::ostream& os) const {
    printBaseRow(os);
    os << padRight("第 " + issue_ + " 期", 14) << " "
       << cycle_ << "\n";
}

std::string Magazine::serialize() const {
    std::ostringstream oss;
    oss << "杂志" << kFieldSep
        << serializeBase() << kFieldSep
        << safeField(issue_) << kFieldSep
        << safeField(cycle_) << kFieldSep
        << safeField(intro());
    return oss.str();
}

} // namespace lib
