#pragma once
// ============================================================================
//  Student.h  --  学生借阅人
//  实验二要求：学号、姓名、院系、最大借阅图书数量
// ============================================================================
#include <string>

#include "reader/Reader.h"

namespace lib {

class Student : public Reader {
public:
    Student(const std::string& id,
            const std::string& name,
            const std::string& dept,
            const std::string& major,
            const std::string& password);

    const std::string& major() const { return major_; }
    void setMajor(const std::string& v) { major_ = v; }

    std::string typeName() const override { return "学生"; }
    int maxBorrow() const override { return kStudentMaxBorrow; }
    int borrowDays() const override { return kStudentBorrowDays; }
    void showInfo(std::ostream& os) const override;
    std::string serialize() const override;

private:
    std::string major_;   // 专业
};

} // namespace lib
