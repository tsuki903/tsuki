#include "library/ConsoleApp.h"

#include <iostream>

#include "book/Book.h"
#include "book/EBook.h"
#include "book/Magazine.h"
#include "reader/Student.h"
#include "reader/Teacher.h"

namespace lib {

ConsoleApp::ConsoleApp(const std::string& dataDir) : lib_(dataDir) {}

void ConsoleApp::banner(const std::string& title) const {
    clearScreen();
    std::cout << "============================================================\n";
    std::cout << "  " << title << "\n";
    std::cout << "============================================================\n";
}

void ConsoleApp::tip(const std::string& msg) const {
    std::cout << "\n>> " << msg << "\n";
}

std::string ConsoleApp::askIsbn() {
    while (true) {
        std::string isbn = readLine("  书号（10 位或 13 位数字）: ");
        if (isValidIsbn(isbn)) return isbn;
        std::cout << "  ! 书号格式非法：需为 10 位或 13 位数字，且 13 位要通过校验位验证。\n";
        std::cout << "    例如 9787115428028 是合法的，9787115428020 是非法（校验位不对）。\n";
    }
}

// ============================================================ 入口
void ConsoleApp::run() {
    if (!lib_.loadAll()) {
        std::cout << "未检测到数据文件，正在生成演示数据……\n";
        lib_.seed();
        std::cout << "演示数据已写入目录 " << lib_.dataDir() << "\n";
    }
    std::cout << "数据目录：" << lib_.dataDir() << "\n";
    pauseScreen();
    mainMenu();
    std::cout << "\n感谢使用，数据已保存。再见。\n";
}

void ConsoleApp::mainMenu() {
    while (true) {
        banner("图书馆借阅管理系统");
        std::cout << "  1. 管理员登录（账号 admin / 密码 admin）\n";
        std::cout << "  2. 借阅人登录\n";
        std::cout << "  3. 注册新借阅人\n";
        std::cout << "  4. 浏览全部馆藏（无需登录）\n";
        std::cout << "  0. 退出系统\n";
        int c = readInt("请选择: ", 0, 4);

        if (c == 0) return;
        if (c == 3) { registerReaderFlow(); continue; }
        if (c == 4) {
            banner("全部馆藏");
            listResources(lib_.searchByTitle(""));
            pauseScreen();
            continue;
        }

        banner(c == 1 ? "管理员登录" : "借阅人登录");
        std::string id = readLine("  账号: ");
        std::string pwd = readLine("  密码: ");

        Reader* who = nullptr;
        LoginResult r = lib_.login(id, pwd, who);
        if (r == LoginResult::Admin) {
            std::cout << "\n登录成功，欢迎管理员。\n";
            pauseScreen();
            adminLoop();
        } else if (r == LoginResult::Reader) {
            std::cout << "\n登录成功，欢迎 " << who->name() << "（" << who->typeName() << "）。\n";
            pauseScreen();
            readerLoop(who);
        } else {
            std::cout << "\n>> 账号或密码错误。\n";
            pauseScreen();
        }
    }
}

// ============================================================ 管理员
void ConsoleApp::adminLoop() {
    while (true) {
        banner("管理员菜单");
        std::cout << "  1. 馆藏管理\n";
        std::cout << "  2. 借阅人管理\n";
        std::cout << "  3. 借还业务\n";
        std::cout << "  4. 统计信息\n";
        std::cout << "  0. 注销（返回主菜单）\n";
        int c = readInt("请选择: ", 0, 4);
        if (c == 0) return;
        switch (c) {
        case 1: resourceMenu(); break;
        case 2: readerMenu(); break;
        case 3: circulationMenu(); break;
        case 4: showStatistics(); pauseScreen(); break;
        default: break;
        }
    }
}

// ------------------------------------------------------------ 馆藏管理
void ConsoleApp::resourceMenu() {
    while (true) {
        banner("馆藏管理");
        std::cout << "  1. 查看全部馆藏\n";
        std::cout << "  2. 按书名检索\n";
        std::cout << "  3. 查看某资源详情\n";
        std::cout << "  4. 新增资源\n";
        std::cout << "  5. 增加已有资源藏量\n";
        std::cout << "  6. 减少已有资源藏量\n";
        std::cout << "  7. 删除资源\n";
        std::cout << "  0. 返回\n";
        int c = readInt("请选择: ", 0, 7);
        if (c == 0) return;
        switch (c) {
        case 1: listResources(lib_.resources()); pauseScreen(); break;
        case 2: {
            std::string kw = readLine("  书名关键字（直接回车列出全部）: ", true);
            std::vector<Resource*> found = lib_.searchByTitle(kw);
            listResources(found);
            pauseScreen();
            break;
        }
        case 3: showResourceDetail(); pauseScreen(); break;
        case 4: addResourceFlow(); pauseScreen(); break;
        case 5: changeCopiesFlow(true); pauseScreen(); break;
        case 6: changeCopiesFlow(false); pauseScreen(); break;
        case 7: removeResourceFlow(); pauseScreen(); break;
        default: break;
        }
    }
}

void ConsoleApp::listResources(const std::vector<Resource*>& list) {
    if (list.empty()) {
        std::cout << "\n（没有符合条件的资源）\n";
        return;
    }
    std::cout << "\n共 " << list.size() << " 条资源：\n";
    Resource::printTableHeader(std::cout);
    for (size_t i = 0; i < list.size(); ++i) {
        // 基类指针调用虚函数 showInfo()，自动分派到各自的派生类实现
        list[i]->showInfo(std::cout);
    }
}

void ConsoleApp::showResourceDetail() {
    std::string isbn = askIsbn();
    Resource* r = lib_.findResource(isbn);
    if (r == nullptr) {
        tip("未找到该资源");
        return;
    }
    std::cout << "\n【资源详情】\n";
    std::cout << "  书号    : " << r->isbn() << "\n";
    std::cout << "  书名    : " << r->title() << "\n";
    std::cout << "  类型    : " << r->typeName() << "\n";
    std::cout << "  出版社  : " << r->publisher() << "\n";
    std::cout << "  价格    : " << formatMoney(r->price()) << " 元\n";
    if (r->supportsCopies()) {
        std::cout << "  藏量    : 共 " << r->total() << " 册，可借 " << r->available()
                  << " 册，已借出 " << r->borrowedCopies() << " 册\n";
    } else {
        std::cout << "  藏量    : 不限（电子资源可无限借阅）\n";
    }

    // dynamic_cast 演示 RTTI：基类指针向下转型，取派生类特有字段
    if (const Book* b = dynamic_cast<const Book*>(r)) {
        std::cout << "  作者    : " << b->author() << "\n";
        std::cout << "  页数    : " << b->pages() << " 页\n";
    } else if (const Magazine* m = dynamic_cast<const Magazine*>(r)) {
        std::cout << "  期号    : " << m->issue() << "\n";
        std::cout << "  周期    : " << m->cycle() << "\n";
    } else if (const EBook* e = dynamic_cast<const EBook*>(r)) {
        std::cout << "  格式    : " << e->format() << "\n";
        std::cout << "  大小    : " << formatMoney(e->sizeMb()) << " MB\n";
    }
    std::cout << "  简介    : " << r->intro() << "\n";

    // 当前借阅中的记录
    bool any = false;
    for (size_t i = 0; i < lib_.records().size(); ++i) {
        const BorrowRecord& rec = lib_.records()[i];
        if (rec.isbn() != isbn || rec.returned()) continue;
        if (!any) {
            std::cout << "\n  当前借阅中：\n";
            BorrowRecord::printTableHeader(std::cout);
            any = true;
        }
        rec.showInfo(std::cout);
    }
    if (!any) std::cout << "\n  （当前没有外借记录）\n";
}

void ConsoleApp::addResourceFlow() {
    std::cout << "\n新增资源——请选择类型：\n";
    std::cout << "  1. 一般图书\n  2. 杂志\n  3. 电子资源\n  0. 取消\n";
    int type = readInt("请选择: ", 0, 3);
    if (type == 0) return;

    std::string isbn = askIsbn();
    std::string title = readLine("  书名: ");
    std::string pub = readLine("  出版社: ");
    double price = readDouble("  价格（元）: ");

    Resource* res = nullptr;
    std::string msg;

    if (type == 1) {
        int total = readInt("  藏量（册）: ", 1, 9999);
        std::string author = readLine("  作者: ");
        int pages = readInt("  页数: ", 1, 99999);
        std::string intro = readLine("  简介（可留空）: ", true);
        res = new Book(isbn, title, pub, price, total, author, pages, intro.c_str());
    } else if (type == 2) {
        int total = readInt("  藏量（册）: ", 1, 9999);
        std::string issue = readLine("  期号（如 2026-11）: ");
        std::string cycle = readLine("  发行周期（周刊/月刊/季刊）: ");
        std::string intro = readLine("  简介（可留空）: ", true);
        res = new Magazine(isbn, title, pub, price, total, issue, cycle, intro.c_str());
    } else {
        std::string format = readLine("  文件格式（PDF/EPUB/MOBI）: ");
        double sizeMb = readDouble("  文件大小（MB）: ");
        std::string intro = readLine("  简介（可留空）: ", true);
        res = new EBook(isbn, title, pub, price, format, sizeMb, intro.c_str());
    }

    if (!lib_.addResource(res, msg)) {
        tip("新增失败：" + msg);
    } else {
        tip(msg);
    }
}

void ConsoleApp::changeCopiesFlow(bool increase) {
    std::cout << (increase ? "\n增加藏量\n" : "\n减少藏量\n");
    std::string isbn = askIsbn();
    Resource* r = lib_.findResource(isbn);
    if (r == nullptr) { tip("未找到该资源"); return; }
    std::cout << "  当前：" << r->title() << "，藏量 " << r->total()
              << " 册，可借 " << r->available() << " 册\n";
    int n = readInt("  变动数量: ", 1, 9999);
    std::string msg;
    bool ok = increase ? lib_.increaseCopies(isbn, n, msg) : lib_.decreaseCopies(isbn, n, msg);
    tip(ok ? msg : ("操作失败：" + msg));
}

void ConsoleApp::removeResourceFlow() {
    std::cout << "\n删除资源\n";
    std::string isbn = askIsbn();
    Resource* r = lib_.findResource(isbn);
    if (r == nullptr) { tip("未找到该资源"); return; }
    std::cout << "  即将删除：" << r->title() << "（" << r->typeName() << "）\n";
    if (!readYesNo("  确认删除？(y/n): ")) { tip("已取消"); return; }
    std::string msg;
    tip(lib_.removeResource(isbn, msg) ? msg : ("删除失败：" + msg));
}

// ------------------------------------------------------------ 借阅人管理
void ConsoleApp::readerMenu() {
    while (true) {
        banner("借阅人管理");
        std::cout << "  1. 查看全部借阅人\n";
        std::cout << "  2. 新增借阅人\n";
        std::cout << "  3. 修改借阅人信息\n";
        std::cout << "  4. 删除借阅人\n";
        std::cout << "  0. 返回\n";
        int c = readInt("请选择: ", 0, 4);
        if (c == 0) return;
        switch (c) {
        case 1: listReaders(); pauseScreen(); break;
        case 2: addReaderFlow(); pauseScreen(); break;
        case 3: modifyReaderFlow(); pauseScreen(); break;
        case 4: removeReaderFlow(); pauseScreen(); break;
        default: break;
        }
    }
}

void ConsoleApp::listReaders() {
    if (lib_.readers().empty()) {
        std::cout << "\n（暂无借阅人）\n";
        return;
    }
    std::cout << "\n共 " << lib_.readers().size() << " 位借阅人：\n";
    Reader::printTableHeader(std::cout);
    for (size_t i = 0; i < lib_.readers().size(); ++i) {
        lib_.readers()[i]->showInfo(std::cout);
    }
}

void ConsoleApp::addReaderFlow() {
    std::cout << "\n新增借阅人——身份：\n  1. 学生\n  2. 教师\n  0. 取消\n";
    int type = readInt("请选择: ", 0, 2);
    if (type == 0) return;

    std::string id = readLine(type == 1 ? "  学号: " : "  工号: ");
    if (lib_.findReader(id) != nullptr) { tip("该编号已存在"); return; }
    std::string name = readLine("  姓名: ");
    std::string dept = readLine("  院系: ");
    std::string extra = readLine(type == 1 ? "  专业: " : "  职称: ");
    std::string pwd = readLine("  初始密码（直接回车用 123456）: ", true);
    if (pwd.empty()) pwd = "123456";

    Reader* r = (type == 1) ? static_cast<Reader*>(new Student(id, name, dept, extra, pwd))
                            : static_cast<Reader*>(new Teacher(id, name, dept, extra, pwd));
    std::string msg;
    tip(lib_.addReader(r, msg) ? (msg + "，初始密码 " + pwd) : ("新增失败：" + msg));
}

void ConsoleApp::modifyReaderFlow() {
    std::string id = readLine("\n  要修改的编号: ");
    Reader* r = lib_.findReader(id);
    if (r == nullptr) { tip("未找到该借阅人"); return; }

    std::cout << "  当前："; r->showInfo(std::cout);
    std::cout << "\n  1. 改姓名\n  2. 改院系\n  3. 改专业/职称\n  4. 重置密码\n  0. 取消\n";
    int c = readInt("请选择: ", 0, 4);
    if (c == 0) return;

    if (c == 1) r->setName(readLine("  新姓名: "));
    else if (c == 2) r->setDept(readLine("  新院系: "));
    else if (c == 3) {
        std::string extra = readLine("  新的专业/职称: ");
        if (Student* s = dynamic_cast<Student*>(r)) s->setMajor(extra);
        else if (Teacher* t = dynamic_cast<Teacher*>(r)) t->setTitle(extra);
    } else if (c == 4) {
        std::string pwd = readLine("  新密码（直接回车用 123456）: ", true);
        r->setPassword(pwd.empty() ? "123456" : pwd);
    }
    lib_.saveReaders();
    tip("修改成功");
}

void ConsoleApp::removeReaderFlow() {
    std::string id = readLine("\n  要删除的编号: ");
    Reader* r = lib_.findReader(id);
    if (r == nullptr) { tip("未找到该借阅人"); return; }
    std::cout << "  即将删除："; r->showInfo(std::cout);
    if (!readYesNo("  确认删除？(y/n): ")) { tip("已取消"); return; }
    std::string msg;
    tip(lib_.removeReader(id, msg) ? msg : ("删除失败：" + msg));
}

// ------------------------------------------------------------ 借还业务
void ConsoleApp::circulationMenu() {
    while (true) {
        banner("借还业务");
        std::cout << "  1. 办理借书\n";
        std::cout << "  2. 办理还书\n";
        std::cout << "  3. 查询某人的借阅情况\n";
        std::cout << "  4. 逾期清单\n";
        std::cout << "  5. 全部借阅流水\n";
        std::cout << "  0. 返回\n";
        int c = readInt("请选择: ", 0, 5);
        if (c == 0) return;
        switch (c) {
        case 1: borrowFlow(); pauseScreen(); break;
        case 2: returnFlow(); pauseScreen(); break;
        case 3: {
            std::string id = readLine("\n  借阅人编号: ");
            queryReaderRecords(id);
            pauseScreen();
            break;
        }
        case 4: showOverdueList(); pauseScreen(); break;
        case 5: showAllRecords(); pauseScreen(); break;
        default: break;
        }
    }
}

void ConsoleApp::borrowFlow() {
    std::cout << "\n办理借书\n";
    std::string id = readLine("  借阅人编号: ");
    Reader* rd = lib_.findReader(id);
    if (rd == nullptr) { tip("借阅人不存在"); return; }
    std::cout << "  " << rd->name() << "（" << rd->typeName() << "）已借 "
              << rd->borrowedCount() << "/" << rd->maxBorrow() << " 册\n";

    std::string isbn = askIsbn();
    std::string msg;
    tip(lib_.borrowBook(id, isbn, msg) ? msg : ("借阅失败：" + msg));
}

void ConsoleApp::returnFlow() {
    std::cout << "\n办理还书\n";
    std::string id = readLine("  借阅人编号: ");
    if (lib_.findReader(id) == nullptr) { tip("借阅人不存在"); return; }
    std::string isbn = askIsbn();
    std::string msg;
    tip(lib_.returnBook(id, isbn, msg) ? msg : ("归还失败：" + msg));
}

void ConsoleApp::queryReaderRecords(const std::string& readerId) {
    Reader* rd = lib_.findReader(readerId);
    if (rd == nullptr) { tip("借阅人不存在"); return; }

    std::cout << "\n【" << rd->name() << " 的借阅情况】\n";
    rd->showInfo(std::cout);
    std::cout << "  当前额度：" << rd->borrowedCount() << "/" << rd->maxBorrow()
              << "，剩余可借 " << rd->remainingQuota() << " 册\n";
    if (lib_.hasOverdue(readerId)) std::cout << "  ⚠ 存在逾期未还的记录\n";

    std::vector<BorrowRecord> list = lib_.recordsOf(readerId);
    if (list.empty()) { std::cout << "\n  （暂无借阅流水）\n"; return; }
    std::cout << "\n";
    BorrowRecord::printTableHeader(std::cout);
    for (size_t i = 0; i < list.size(); ++i) list[i].showInfo(std::cout);
}

void ConsoleApp::showOverdueList() {
    std::cout << "\n【逾期清单】\n";
    std::vector<BorrowRecord> list = lib_.overdueRecords();
    if (list.empty()) { std::cout << "  当前没有逾期记录。\n"; return; }
    BorrowRecord::printTableHeader(std::cout);
    for (size_t i = 0; i < list.size(); ++i) list[i].showInfo(std::cout);
}

void ConsoleApp::showAllRecords() {
    std::cout << "\n【全部借阅流水】\n";
    if (lib_.records().empty()) { std::cout << "  暂无流水。\n"; return; }
    BorrowRecord::printTableHeader(std::cout);
    for (size_t i = 0; i < lib_.records().size(); ++i) lib_.records()[i].showInfo(std::cout);
}

void ConsoleApp::showStatistics() {
    banner("统计信息");
    int copies = 0, available = 0;
    for (size_t i = 0; i < lib_.resources().size(); ++i) {
        copies += lib_.resources()[i]->total();
        available += lib_.resources()[i]->available();
    }
    int active = 0;
    for (size_t i = 0; i < lib_.records().size(); ++i) {
        if (!lib_.records()[i].returned()) ++active;
    }
    std::cout << "  资源种类    : " << lib_.resources().size() << " 种\n";
    std::cout << "  馆藏总册数  : " << copies << " 册（可借 " << available << " 册）\n";
    std::cout << "  借阅人      : " << lib_.readers().size() << " 人\n";
    std::cout << "  在借记录    : " << active << " 条\n";
    std::cout << "  逾期记录    : " << lib_.overdueRecords().size() << " 条\n";
    std::cout << "  历史流水    : " << lib_.records().size() << " 条\n";
}

// ============================================================ 借阅人自助
void ConsoleApp::readerLoop(Reader* who) {
    while (true) {
        banner("借阅人菜单 —— " + who->name() + "（" + who->typeName() + "）");
        std::cout << "  1. 浏览全部馆藏\n";
        std::cout << "  2. 按书名检索\n";
        std::cout << "  3. 借书\n";
        std::cout << "  4. 还书\n";
        std::cout << "  5. 我的借阅情况\n";
        std::cout << "  6. 修改密码\n";
        std::cout << "  0. 注销（返回主菜单）\n";
        int c = readInt("请选择: ", 0, 6);
        if (c == 0) return;
        switch (c) {
        case 1: listResources(lib_.resources()); pauseScreen(); break;
        case 2: readerSearchFlow(); pauseScreen(); break;
        case 3: readerBorrowFlow(who); pauseScreen(); break;
        case 4: readerReturnFlow(who); pauseScreen(); break;
        case 5: readerMyRecordsFlow(who); pauseScreen(); break;
        case 6: readerChangePasswordFlow(who); pauseScreen(); break;
        default: break;
        }
    }
}

void ConsoleApp::readerSearchFlow() {
    std::string kw = readLine("  书名关键字（直接回车列出全部）: ", true);
    listResources(lib_.searchByTitle(kw));
}

void ConsoleApp::readerBorrowFlow(Reader* who) {
    std::cout << "\n借书\n  您当前已借 " << who->borrowedCount() << "/" << who->maxBorrow()
              << " 册，剩余额度 " << who->remainingQuota() << " 册\n";
    std::string isbn = askIsbn();
    std::string msg;
    tip(lib_.borrowBook(who->id(), isbn, msg) ? msg : ("借阅失败：" + msg));
}

void ConsoleApp::readerReturnFlow(Reader* who) {
    std::cout << "\n还书\n  您当前在借：";
    if (who->borrowedIsbns().empty()) {
        std::cout << "（无）\n";
        return;
    }
    std::cout << "\n";
    for (size_t i = 0; i < who->borrowedIsbns().size(); ++i) {
        Resource* r = lib_.findResource(who->borrowedIsbns()[i]);
        std::cout << "    - " << who->borrowedIsbns()[i];
        if (r != nullptr) std::cout << "  " << r->title();
        std::cout << "\n";
    }
    std::string isbn = askIsbn();
    std::string msg;
    tip(lib_.returnBook(who->id(), isbn, msg) ? msg : ("归还失败：" + msg));
}

void ConsoleApp::readerMyRecordsFlow(Reader* who) {
    queryReaderRecords(who->id());
}

void ConsoleApp::readerChangePasswordFlow(Reader* who) {
    std::cout << "\n修改密码\n";
    std::string oldPwd = readLine("  原密码: ");
    if (oldPwd != who->password()) { tip("原密码不正确"); return; }
    std::string p1 = readLine("  新密码: ");
    std::string p2 = readLine("  再次输入新密码: ");
    if (p1 != p2) { tip("两次输入不一致，未修改"); return; }
    who->setPassword(p1);
    lib_.saveReaders();
    tip("密码修改成功");
}

// ============================================================ 注册
void ConsoleApp::registerReaderFlow() {
    banner("注册借阅人");
    std::cout << "  1. 学生\n  2. 教师\n  0. 取消\n";
    int type = readInt("请选择身份: ", 0, 2);
    if (type == 0) return;

    std::string id = readLine(type == 1 ? "  学号: " : "  工号: ");
    if (lib_.findReader(id) != nullptr) { tip("该编号已被注册"); pauseScreen(); return; }
    std::string name = readLine("  姓名: ");
    std::string dept = readLine("  院系: ");
    std::string extra = readLine(type == 1 ? "  专业: " : "  职称: ");
    std::string pwd = readLine("  密码: ");

    Reader* r = (type == 1) ? static_cast<Reader*>(new Student(id, name, dept, extra, pwd))
                            : static_cast<Reader*>(new Teacher(id, name, dept, extra, pwd));
    std::string msg;
    tip(lib_.addReader(r, msg) ? "注册成功，请用该账号登录。" : ("注册失败：" + msg));
    pauseScreen();
}

} // namespace lib
