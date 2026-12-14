#pragma once
// ============================================================================
//  ConsoleApp.h  --  控制台交互层
//  负责菜单、输入输出与把用户操作翻译成 Library 的业务调用。
//  业务规则都在 Library / Reader / Resource 里，界面层不重复判断。
// ============================================================================
#include <string>
#include <vector>

#include "library/Library.h"

namespace lib {

class ConsoleApp {
public:
    explicit ConsoleApp(const std::string& dataDir = "data");
    void run();

private:
    // ---- 顶层 ----
    void mainMenu();
    void adminLoop();
    void readerLoop(Reader* who);
    void registerReaderFlow();

    // ---- 管理员：馆藏 ----
    void resourceMenu();
    void listResources(const std::vector<Resource*>& list);
    void showResourceDetail();
    void addResourceFlow();
    void changeCopiesFlow(bool increase);
    void removeResourceFlow();

    // ---- 管理员：借阅人 ----
    void readerMenu();
    void listReaders();
    void addReaderFlow();
    void modifyReaderFlow();
    void removeReaderFlow();

    // ---- 管理员：借还 ----
    void circulationMenu();
    void borrowFlow();
    void returnFlow();
    void queryReaderRecords(const std::string& readerId);
    void showOverdueList();
    void showAllRecords();
    void showStatistics();

    // ---- 借阅人自助 ----
    void readerSearchFlow();
    void readerBorrowFlow(Reader* who);
    void readerReturnFlow(Reader* who);
    void readerMyRecordsFlow(Reader* who);
    void readerChangePasswordFlow(Reader* who);

    // ---- 小工具 ----
    std::string askIsbn();
    void banner(const std::string& title) const;
    void tip(const std::string& msg) const;

    Library lib_;
};

} // namespace lib
