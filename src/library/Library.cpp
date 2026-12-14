#include "library/Library.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "book/Book.h"
#include "book/EBook.h"
#include "book/Magazine.h"
#include "reader/Student.h"
#include "reader/Teacher.h"

namespace lib {

namespace fs = std::filesystem;

// 管理员账号不走 Reader 体系：管理员是“维护数据的人”，不是“借书的人”
static const char* kAdminId = "admin";
static const char* kAdminPwd = "admin";

Library::Library(const std::string& dataDir) : dataDir_(dataDir) {
    std::error_code ec;
    fs::create_directories(dataDir_, ec);   // 目录已存在时静默忽略
}

Library::~Library() {
    for (size_t i = 0; i < resources_.size(); ++i) delete resources_[i];
    resources_.clear();
    for (size_t i = 0; i < readers_.size(); ++i) delete readers_[i];
    readers_.clear();
    records_.clear();
}

std::string Library::pathOf(const char* fileName) const {
    return dataDir_ + "/" + fileName;
}

// ============================================================ 持久化
bool Library::loadAll() {
    const std::string pRes = pathOf("resources.txt");
    const std::string pRd = pathOf("readers.txt");
    const std::string pRec = pathOf("records.txt");
    if (!fs::exists(pRes) && !fs::exists(pRd) && !fs::exists(pRec)) return false;

    std::string line;

    std::ifstream inRes(pRes);
    while (std::getline(inRes, line)) {
        if (line.empty()) continue;
        Resource* r = Resource::fromLine(line);
        if (r != nullptr) resources_.push_back(r);
    }

    std::ifstream inRd(pRd);
    while (std::getline(inRd, line)) {
        if (line.empty()) continue;
        Reader* r = Reader::fromLine(line);
        if (r != nullptr) readers_.push_back(r);
    }

    std::ifstream inRec(pRec);
    while (std::getline(inRec, line)) {
        if (line.empty()) continue;
        BorrowRecord rec;
        if (BorrowRecord::fromLine(line, rec)) records_.push_back(rec);
    }

    // 文件里没有单独保存“某人当前借了哪些书”，这里按未归还的流水重建，
    // 保证重启后借阅额度、重复借阅判断依然准确。
    for (size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].returned()) continue;
        Reader* rd = findReader(records_[i].readerId());
        if (rd != nullptr && !rd->hasBorrowed(records_[i].isbn())) {
            rd->restoreBorrowedIsbn(records_[i].isbn());
        }
    }
    return true;
}

void Library::saveResources() const {
    std::ofstream out(pathOf("resources.txt"), std::ios::trunc);
    if (!out) {
        std::cerr << "  ! 无法写入 " << pathOf("resources.txt") << "\n";
        return;
    }
    for (size_t i = 0; i < resources_.size(); ++i) {
        out << resources_[i]->serialize() << "\n";
    }
}

void Library::saveReaders() const {
    std::ofstream out(pathOf("readers.txt"), std::ios::trunc);
    if (!out) {
        std::cerr << "  ! 无法写入 " << pathOf("readers.txt") << "\n";
        return;
    }
    for (size_t i = 0; i < readers_.size(); ++i) {
        out << readers_[i]->serialize() << "\n";
    }
}

void Library::saveRecords() const {
    std::ofstream out(pathOf("records.txt"), std::ios::trunc);
    if (!out) {
        std::cerr << "  ! 无法写入 " << pathOf("records.txt") << "\n";
        return;
    }
    for (size_t i = 0; i < records_.size(); ++i) {
        out << records_[i].serialize() << "\n";
    }
}

// ============================================================ 种子数据
void Library::seed() {
    Date today = Date::today();

    resources_.push_back(new Book("9787115428028", "C++ Primer（第5版）", "电子工业出版社",
                                  128.00, 5, "Stanley B. Lippman", 838,
                                  "C++ 经典入门教材，配套本课程使用"));
    resources_.push_back(new Book("9787302510987", "数据结构（C++语言版）", "清华大学出版社",
                                  59.00, 3, "邓俊辉", 456,
                                  "以 C++ 描述的数据结构与算法教材"));
    resources_.push_back(new Book("9787115542618", "算法导论（原书第3版）", "机械工业出版社",
                                  158.00, 2, "Thomas H. Cormen", 1024,
                                  "算法领域的标准参考书"));
    resources_.push_back(new Magazine("9787020135868", "读者（2026年第11期）", "读者出版传媒",
                                      12.00, 4, "2026-11", "月刊",
                                      "综合类文摘杂志"));
    resources_.push_back(new EBook("9787030684516", "深入理解计算机系统（电子版）", "机械工业出版社",
                                   89.00, "EPUB", 25.6,
                                   "在线资源，凭账号可直接借阅，无库存限制"));

    readers_.push_back(new Student("2023001", "张伟", "计算机学院", "软件工程", "123456"));
    readers_.push_back(new Student("2023002", "李思思", "计算机学院", "计算机科学与技术", "123456"));
    readers_.push_back(new Student("2024003", "王强", "信息工程学院", "网络工程", "123456"));
    readers_.push_back(new Teacher("T1001", "刘畅", "计算机学院", "副教授", "123456"));

    // 一条“逾期未还”的历史记录：让答辩时可以现场演示逾期拦截
    {
        BorrowRecord rec("9787302510987", "2023001", today.addDays(-45), today.addDays(-15), true);
        records_.push_back(rec);
        Resource* r = findResource("9787302510987");
        if (r != nullptr) r->takeOne();
        Reader* rd = findReader("2023001");
        if (rd != nullptr) rd->restoreBorrowedIsbn("9787302510987");
    }
    // 一条正常在借记录
    {
        BorrowRecord rec("9787115428028", "2023002", today.addDays(-5), today.addDays(25), true);
        records_.push_back(rec);
        Resource* r = findResource("9787115428028");
        if (r != nullptr) r->takeOne();
        Reader* rd = findReader("2023002");
        if (rd != nullptr) rd->restoreBorrowedIsbn("9787115428028");
    }

    saveResources();
    saveReaders();
    saveRecords();
}

// ============================================================ 馆藏管理
Resource* Library::findResource(const std::string& isbn) const {
    for (size_t i = 0; i < resources_.size(); ++i) {
        if (resources_[i]->isbn() == isbn) return resources_[i];
    }
    return nullptr;
}

std::vector<Resource*> Library::searchByTitle(const std::string& keyword) const {
    std::vector<Resource*> out;
    for (size_t i = 0; i < resources_.size(); ++i) {
        if (keyword.empty() || resources_[i]->title().find(keyword) != std::string::npos) {
            out.push_back(resources_[i]);
        }
    }
    return out;
}

bool Library::addResource(Resource* r, std::string& msg) {
    if (r == nullptr) { msg = "资源对象为空"; return false; }

    Resource* exist = findResource(r->isbn());
    if (exist != nullptr) {
        // 同一种书重复登记 = 增加藏量
        int n = r->total();
        if (n <= 0) { delete r; msg = "增加数量必须大于 0"; return false; }
        exist->increaseCopies(n);
        delete r;                     // 归并到已有对象，新的临时对象释放掉
        saveResources();
        msg = "该书号已存在，已为其增加 " + std::to_string(n) + " 册藏量";
        return true;
    }
    resources_.push_back(r);
    saveResources();
    msg = "新增资源成功";
    return true;
}

bool Library::removeResource(const std::string& isbn, std::string& msg) {
    for (size_t i = 0; i < resources_.size(); ++i) {
        if (resources_[i]->isbn() != isbn) continue;
        // 还有未归还的借阅记录时不允许下架
        for (size_t k = 0; k < records_.size(); ++k) {
            if (!records_[k].returned() && records_[k].isbn() == isbn) {
                msg = "该资源仍有未归还的借阅记录，不能删除";
                return false;
            }
        }
        delete resources_[i];
        resources_.erase(resources_.begin() + static_cast<long>(i));
        saveResources();
        msg = "删除成功";
        return true;
    }
    msg = "未找到该书号对应的资源";
    return false;
}

bool Library::increaseCopies(const std::string& isbn, int n, std::string& msg) {
    if (n <= 0) { msg = "增加数量必须大于 0"; return false; }
    Resource* r = findResource(isbn);
    if (r == nullptr) { msg = "未找到该书号对应的资源"; return false; }
    if (!r->supportsCopies()) { msg = "电子资源没有藏量概念，无需增减"; return false; }
    r->increaseCopies(n);
    saveResources();
    msg = "已增加 " + std::to_string(n) + " 册，当前藏量 " + std::to_string(r->total());
    return true;
}

bool Library::decreaseCopies(const std::string& isbn, int n, std::string& msg) {
    if (n <= 0) { msg = "减少数量必须大于 0"; return false; }
    Resource* r = findResource(isbn);
    if (r == nullptr) { msg = "未找到该书号对应的资源"; return false; }
    if (!r->supportsCopies()) { msg = "电子资源没有藏量概念，无需增减"; return false; }
    if (!r->decreaseCopies(n)) {
        msg = "不能减少：减少后藏量会少于已借出的数量";
        return false;
    }
    saveResources();
    msg = "已减少 " + std::to_string(n) + " 册，当前藏量 " + std::to_string(r->total());
    return true;
}

// ============================================================ 借阅人管理
Reader* Library::findReader(const std::string& id) const {
    for (size_t i = 0; i < readers_.size(); ++i) {
        if (readers_[i]->id() == id) return readers_[i];
    }
    return nullptr;
}

bool Library::addReader(Reader* r, std::string& msg) {
    if (r == nullptr) { msg = "借阅人对象为空"; return false; }
    if (findReader(r->id()) != nullptr) {
        delete r;
        msg = "该编号已存在，不能重复登记";
        return false;
    }
    readers_.push_back(r);
    saveReaders();
    msg = "新增借阅人成功";
    return true;
}

bool Library::removeReader(const std::string& id, std::string& msg) {
    for (size_t i = 0; i < readers_.size(); ++i) {
        if (readers_[i]->id() != id) continue;
        if (readers_[i]->borrowedCount() > 0) {
            msg = "该借阅人还有未归还的书，不能销户";
            return false;
        }
        delete readers_[i];
        readers_.erase(readers_.begin() + static_cast<long>(i));
        saveReaders();
        msg = "删除成功";
        return true;
    }
    msg = "未找到该编号的借阅人";
    return false;
}

LoginResult Library::login(const std::string& id, const std::string& pwd, Reader*& who) const {
    who = nullptr;
    if (id == kAdminId) {
        return (pwd == kAdminPwd) ? LoginResult::Admin : LoginResult::Failed;
    }
    Reader* r = findReader(id);
    if (r != nullptr && r->password() == pwd) {
        who = r;
        return LoginResult::Reader;
    }
    return LoginResult::Failed;
}

// ============================================================ 借还业务
bool Library::hasOverdue(const std::string& readerId) const {
    Date today = Date::today();
    for (size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].readerId() == readerId && records_[i].isOverdue(today)) return true;
    }
    return false;
}

bool Library::borrowBook(const std::string& readerId, const std::string& isbn, std::string& msg) {
    Reader* rd = findReader(readerId);
    if (rd == nullptr) { msg = "借阅人不存在"; return false; }
    Resource* res = findResource(isbn);
    if (res == nullptr) { msg = "未找到书号为 " + isbn + " 的资源"; return false; }
    if (hasOverdue(readerId)) {
        msg = "该借阅人有逾期未还的图书，请先归还后再借阅";
        return false;
    }

    BorrowRecord rec;
    BorrowResult r = rd->borrow(*res, Date::today(), rec);
    switch (r) {
    case BorrowResult::Ok:
        records_.push_back(rec);
        saveResources();
        saveRecords();
        if (rec.hasDueDate()) {
            msg = "借阅成功，请于 " + rec.dueDate().toString() + " 前归还";
        } else {
            msg = "借阅成功（电子资源长期有效，无需归还）";
        }
        return true;
    case BorrowResult::Duplicate:
        msg = "该书您已借阅且尚未归还，不能重复借阅";
        return false;
    case BorrowResult::LimitReached:
        msg = "已达个人借阅上限（" + std::to_string(rd->maxBorrow()) + " 册），请先归还部分图书";
        return false;
    case BorrowResult::NotAvailable:
        msg = "该资源的可借副本已全部借出";
        return false;
    default:
        msg = "借阅失败";
        return false;
    }
}

bool Library::returnBook(const std::string& readerId, const std::string& isbn, std::string& msg) {
    Reader* rd = findReader(readerId);
    if (rd == nullptr) { msg = "借阅人不存在"; return false; }
    Resource* res = findResource(isbn);
    if (res == nullptr) { msg = "未找到该资源"; return false; }

    // 从后往前找最近一条“未归还”的记录
    for (size_t i = records_.size(); i-- > 0;) {
        if (records_[i].readerId() == readerId && records_[i].isbn() == isbn &&
            !records_[i].returned()) {
            Date today = Date::today();
            int od = records_[i].overdueDays(today);
            records_[i].markReturned(today);
            rd->giveBack(*res);
            saveResources();
            saveRecords();
            if (od > 0) {
                msg = "归还成功，该书已逾期 " + std::to_string(od) + " 天";
            } else {
                msg = "归还成功";
            }
            return true;
        }
    }
    msg = "没有查到该借阅人对这本书的未归还记录";
    return false;
}

std::vector<BorrowRecord> Library::recordsOf(const std::string& readerId) const {
    std::vector<BorrowRecord> out;
    for (size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].readerId() == readerId) out.push_back(records_[i]);
    }
    return out;
}

std::vector<BorrowRecord> Library::overdueRecords() const {
    std::vector<BorrowRecord> out;
    Date today = Date::today();
    for (size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].isOverdue(today)) out.push_back(records_[i]);
    }
    return out;
}

} // namespace lib
