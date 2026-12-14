#include "reader/BorrowRecord.h"

#include <sstream>

namespace lib {

static const int kColIsbn = 15;
static const int kColRid = 12;
static const int kColDate = 12;
static const int kColState = 14;

BorrowRecord::BorrowRecord()
    : returnDate_(1970, 1, 1), returned_(false), dueDateValid_(true) {}

BorrowRecord::BorrowRecord(const std::string& isbn,
                           const std::string& readerId,
                           const Date& borrowDate,
                           const Date& dueDate,
                           bool dueDateValid)
    : isbn_(isbn),
      readerId_(readerId),
      borrowDate_(borrowDate),
      dueDate_(dueDate),
      returnDate_(1970, 1, 1),
      returned_(false),
      dueDateValid_(dueDateValid) {}

void BorrowRecord::markReturned(const Date& d) {
    returned_ = true;
    returnDate_ = d;
}

bool BorrowRecord::isOverdue(const Date& today) const {
    if (returned_) return false;
    if (!dueDateValid_) return false;             // 电子资源没有逾期概念
    return dueDate_.toDays() < today.toDays();
}

int BorrowRecord::overdueDays(const Date& today) const {
    if (!isOverdue(today)) return 0;
    return static_cast<int>(today.toDays() - dueDate_.toDays());
}

std::string BorrowRecord::serialize() const {
    std::ostringstream oss;
    oss << safeField(isbn_) << kFieldSep
        << safeField(readerId_) << kFieldSep
        << borrowDate_.toString() << kFieldSep
        << (dueDateValid_ ? dueDate_.toString() : kNotReturned) << kFieldSep
        << (returned_ ? returnDate_.toString() : kNotReturned);
    return oss.str();
}

bool BorrowRecord::fromLine(const std::string& line, BorrowRecord& out) {
    std::vector<std::string> f = splitFields(line);
    if (f.size() < 5) return false;

    Date borrowDate;
    if (!Date::parse(f[2], borrowDate)) return false;

    bool dueValid = (f[3] != kNotReturned);
    Date dueDate;
    if (dueValid && !Date::parse(f[3], dueDate)) return false;

    BorrowRecord rec(f[0], f[1], borrowDate, dueDate, dueValid);

    if (f[4] != kNotReturned) {
        Date retDate;
        if (!Date::parse(f[4], retDate)) return false;
        rec.markReturned(retDate);
    }
    out = rec;
    return true;
}

void BorrowRecord::printTableHeader(std::ostream& os) {
    os << padRight("书号", kColIsbn) << " "
       << padRight("借阅人", kColRid) << " "
       << padRight("借出日期", kColDate) << " "
       << padRight("应还日期", kColDate) << " "
       << padRight("归还日期", kColDate) << " "
       << "状态\n"
       << "--------------------------------------------------------------------------------\n";
}

void BorrowRecord::showInfo(std::ostream& os) const {
    std::string state;
    if (returned_) {
        state = "已归还";
    } else if (!dueDateValid_) {
        state = "在线借阅中";
    } else {
        state = "在借";
        int od = overdueDays(Date::today());
        if (od > 0) state += "（逾期 " + std::to_string(od) + " 天）";
    }
    os << padRight(isbn_, kColIsbn) << " "
       << padRight(readerId_, kColRid) << " "
       << padRight(borrowDate_.toString(), kColDate) << " "
       << padRight(dueDateValid_ ? dueDate_.toString() : std::string("—"), kColDate) << " "
       << padRight(returned_ ? returnDate_.toString() : std::string("—"), kColDate) << " "
       << state << "\n";
}

std::ostream& operator<<(std::ostream& os, const BorrowRecord& r) {
    r.showInfo(os);
    return os;
}

} // namespace lib
