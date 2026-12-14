#include "reader/Student.h"

#include <sstream>

namespace lib {

Student::Student(const std::string& id,
                 const std::string& name,
                 const std::string& dept,
                 const std::string& major,
                 const std::string& password)
    : Reader(id, name, dept, password), major_(major) {}

void Student::showInfo(std::ostream& os) const {
    printBaseRow(os);
    os << padRight(major_, 14) << " "
       << borrowedCount() << "/" << maxBorrow() << "\n";
}

std::string Student::serialize() const {
    std::ostringstream oss;
    oss << "学生" << kFieldSep
        << serializeBase() << kFieldSep
        << safeField(major_) << kFieldSep
        << safeField(password());
    return oss.str();
}

} // namespace lib
