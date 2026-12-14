#pragma once
// ============================================================================
//  Magazine.h  --  杂志（Resource 的派生类）
//  与一般图书的差别：用「期号 + 发行周期」代替「作者 + 页数」
// ============================================================================
#include <string>

#include "book/Resource.h"

namespace lib {

class Magazine : public Resource {
public:
    Magazine(const std::string& isbn,
             const std::string& title,
             const std::string& publisher,
             double price,
             int total,
             const std::string& issue,     // 期号，如 2026-10
             const std::string& cycle,     // 发行周期：周刊 / 半月刊 / 月刊 / 季刊
             const char* intro = "");

    const std::string& issue() const { return issue_; }
    const std::string& cycle() const { return cycle_; }
    void setIssue(const std::string& v) { issue_ = v; }
    void setCycle(const std::string& v) { cycle_ = v; }

    std::string typeName() const override { return "杂志"; }
    void showInfo(std::ostream& os) const override;
    std::string serialize() const override;

private:
    std::string issue_;
    std::string cycle_;
};

} // namespace lib
