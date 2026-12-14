#pragma once
// ============================================================================
//  Library.h  --  图书馆（整体类）
//  * 组合关系：Library 内嵌 vector<Resource*> / vector<Reader*> / vector<BorrowRecord>，
//    三者随 Library 的创建而创建、随 Library 的销毁而销毁；
//  * 容器：实验五要求用 vector 代替对象数组，实现动态增删；
//  * 持久化：实验六要求用 fstream 把对象写到文件，重启后可恢复。
// ============================================================================
#include <string>
#include <vector>

#include "reader/BorrowRecord.h"
#include "reader/Reader.h"
#include "book/Resource.h"

namespace lib {

enum class LoginResult { Admin, Reader, Failed };

class Library {
public:
    explicit Library(const std::string& dataDir = "data");
    ~Library();

    // 内部持有裸指针，禁止拷贝，否则两个 Library 会 delete 同一批对象
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;

    // ---------------- 持久化 ----------------
    // 返回 false 表示三个数据文件都不存在（首次运行），需要调用 seed() 造初始数据
    bool loadAll();
    void saveResources() const;
    void saveReaders() const;
    void saveRecords() const;
    void seed();                        // 灌入演示数据并立即落盘
    const std::string& dataDir() const { return dataDir_; }

    // ---------------- 馆藏管理 ----------------
    const std::vector<Resource*>& resources() const { return resources_; }
    Resource* findResource(const std::string& isbn) const;
    std::vector<Resource*> searchByTitle(const std::string& keyword) const;
    // 接收指针的所有权；ISBN 已存在时改为增加藏量
    bool addResource(Resource* r, std::string& msg);
    bool removeResource(const std::string& isbn, std::string& msg);
    bool increaseCopies(const std::string& isbn, int n, std::string& msg);
    bool decreaseCopies(const std::string& isbn, int n, std::string& msg);

    // ---------------- 借阅人管理 ----------------
    const std::vector<Reader*>& readers() const { return readers_; }
    Reader* findReader(const std::string& id) const;
    bool addReader(Reader* r, std::string& msg);
    bool removeReader(const std::string& id, std::string& msg);
    LoginResult login(const std::string& id, const std::string& pwd, Reader*& who) const;

    // ---------------- 借还业务 ----------------
    bool borrowBook(const std::string& readerId, const std::string& isbn, std::string& msg);
    bool returnBook(const std::string& readerId, const std::string& isbn, std::string& msg);
    std::vector<BorrowRecord> recordsOf(const std::string& readerId) const;
    std::vector<BorrowRecord> overdueRecords() const;
    bool hasOverdue(const std::string& readerId) const;

    // ---------------- 统计 ----------------
    const std::vector<BorrowRecord>& records() const { return records_; }

private:
    std::string pathOf(const char* fileName) const;

    std::string dataDir_;
    std::vector<Resource*> resources_;
    std::vector<Reader*> readers_;
    std::vector<BorrowRecord> records_;
};

} // namespace lib
