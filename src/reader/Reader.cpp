#include "reader/Reader.h"

#include <sstream>

#include "reader/BorrowRecord.h"
#include "book/Resource.h"
#include "reader/Student.h"
#include "reader/Teacher.h"

namespace lib {

static const int kColId = 12;
static const int kColName = 10;
static const int kColType = 8;
static const int kColDept = 18;
static const int kColExtra = 14;

Reader::Reader(const std::string& id,
               const std::string& name,
               const std::string& dept,
               const std::string& password)
    : id_(id), name_(name), dept_(dept), password_(password) {}

Reader::~Reader() {}

bool Reader::hasBorrowed(const std::string& isbn) const {
    for (size_t i = 0; i < borrowed_.size(); ++i) {
        if (borrowed_[i] == isbn) return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
//  依赖关系的落点：形参是 Resource 的对象引用。
//  函数体做了三件事：检查资源能否借出、检查自己是否还有额度、
//  然后同时改变“资源”和“自己”两个对象的状态。
// ---------------------------------------------------------------------------
BorrowResult Reader::borrow(Resource& res, const Date& today, BorrowRecord& outRecord) {
    if (hasBorrowed(res.isbn())) return BorrowResult::Duplicate;
    if (isFull()) return BorrowResult::LimitReached;
    if (!res.canBorrow()) return BorrowResult::NotAvailable;

    res.takeOne();                                  // 改变资源的状态
    borrowed_.push_back(res.isbn());                // 改变自己的状态

    Date due = res.hasDueDate() ? today.addDays(borrowDays()) : today;
    outRecord = BorrowRecord(res.isbn(), id_, today, due, res.hasDueDate());
    return BorrowResult::Ok;
}

bool Reader::giveBack(Resource& res) {
    for (size_t i = 0; i < borrowed_.size(); ++i) {
        if (borrowed_[i] == res.isbn()) {
            borrowed_.erase(borrowed_.begin() + static_cast<long>(i));
            res.giveOne();                          // 资源库存 +1
            return true;
        }
    }
    return false;
}

void Reader::printTableHeader(std::ostream& os) {
    os << padRight("编号", kColId) << " "
       << padRight("姓名", kColName) << " "
       << padRight("身份", kColType) << " "
       << padRight("所属院系", kColDept) << " "
       << padRight("附加信息", kColExtra) << " "
       << "已借/限额\n"
       << "--------------------------------------------------------------------------------\n";
}

void Reader::printBaseRow(std::ostream& os) const {
    os << padRight(id_, kColId) << " "
       << padRight(name_, kColName) << " "
       << padRight(typeName(), kColType) << " "
       << padRight(dept_, kColDept) << " ";
}

void Reader::showInfo(std::ostream& os) const {
    printBaseRow(os);
    os << padRight("-", kColExtra) << " "
       << borrowedCount() << "/" << maxBorrow() << "\n";
}

std::string Reader::serializeBase() const {
    std::ostringstream oss;
    oss << safeField(id_) << kFieldSep
        << safeField(name_) << kFieldSep
        << safeField(dept_);
    return oss.str();
}

// ---------------------------------------------------------------------------
//  与 Resource::fromLine 同样的思路：按首字段的类型标签 new 出对应派生类
// ---------------------------------------------------------------------------
Reader* Reader::fromLine(const std::string& line) {
    std::vector<std::string> f = splitFields(line);
    if (f.size() < 6) return nullptr;

    const std::string& tag = f[0];
    const std::string& id = f[1];
    const std::string& name = f[2];
    const std::string& dept = f[3];
    const std::string& extra = f[4];
    const std::string& pwd = f[5];

    // 同样兼容旧文件里的英文标签
    if (tag == "学生" || tag == "STUDENT") return new Student(id, name, dept, extra, pwd);
    if (tag == "教师" || tag == "TEACHER") return new Teacher(id, name, dept, extra, pwd);
    return nullptr;
}

std::ostream& operator<<(std::ostream& os, const Reader& r) {
    r.showInfo(os);
    return os;
}

} // namespace lib
