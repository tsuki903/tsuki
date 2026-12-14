#pragma once
// ============================================================================
//  BorrowRecord.h  --  一次借阅流水
//  归还后不删除，只把 returned 置真并记下归还日期，从而保留完整借阅历史。
// ============================================================================
#include <iostream>
#include <string>

#include "library/Common.h"

namespace lib {

class BorrowRecord {
public:
    BorrowRecord();
    BorrowRecord(const std::string& isbn,
                 const std::string& readerId,
                 const Date& borrowDate,
                 const Date& dueDate,
                 bool dueDateValid);

    const std::string& isbn() const { return isbn_; }
    const std::string& readerId() const { return readerId_; }
    const Date& borrowDate() const { return borrowDate_; }
    const Date& dueDate() const { return dueDate_; }
    const Date& returnDate() const { return returnDate_; }
    bool returned() const { return returned_; }
    bool hasDueDate() const { return dueDateValid_; }

    void markReturned(const Date& d);

    // 是否逾期：未归还 + 有借期 + 应还日已过
    bool isOverdue(const Date& today) const;
    // 逾期天数（未逾期返回 0）
    int overdueDays(const Date& today) const;

    std::string serialize() const;
    static bool fromLine(const std::string& line, BorrowRecord& out);
    void showInfo(std::ostream& os) const;

    static void printTableHeader(std::ostream& os);

private:
    std::string isbn_;
    std::string readerId_;
    Date borrowDate_;
    Date dueDate_;
    Date returnDate_;
    bool returned_;
    bool dueDateValid_;   // 电子资源没有借期
};

std::ostream& operator<<(std::ostream& os, const BorrowRecord& r);

} // namespace lib
