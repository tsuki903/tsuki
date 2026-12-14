#include "reader/Teacher.h"

#include <sstream>

namespace lib {

Teacher::Teacher(const std::string& id,
                 const std::string& name,
                 const std::string& dept,
                 const std::string& title,
                 const std::string& password)
    : Reader(id, name, dept, password), title_(title) {}

void Teacher::showInfo(std::ostream& os) const {
    printBaseRow(os);
    os << padRight(title_, 14) << " "
       << borrowedCount() << "/" << maxBorrow() << "\n";
}

std::string Teacher::serialize() const {
    std::ostringstream oss;
    oss << "教师" << kFieldSep
        << serializeBase() << kFieldSep
        << safeField(title_) << kFieldSep
        << safeField(password());
    return oss.str();
}

} // namespace lib
