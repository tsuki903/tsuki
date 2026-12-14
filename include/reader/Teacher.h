#pragma once
// ============================================================================
//  Teacher.h  --  教师借阅人
//  实验二要求：工号、姓名、院系、最大借阅图书数量；教师额度与借期都高于学生
// ============================================================================
#include <string>

#include "reader/Reader.h"

namespace lib {

class Teacher : public Reader {
public:
    Teacher(const std::string& id,
            const std::string& name,
            const std::string& dept,
            const std::string& title,
            const std::string& password);

    const std::string& title() const { return title_; }
    void setTitle(const std::string& v) { title_ = v; }

    std::string typeName() const override { return "教师"; }
    int maxBorrow() const override { return kTeacherMaxBorrow; }
    int borrowDays() const override { return kTeacherBorrowDays; }
    void showInfo(std::ostream& os) const override;
    std::string serialize() const override;

private:
    std::string title_;   // 职称
};

} // namespace lib
