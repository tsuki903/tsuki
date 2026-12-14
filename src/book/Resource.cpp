#include "book/Resource.h"

#include <cstring>
#include <iomanip>
#include <sstream>

#include "book/EBook.h"
#include "book/Magazine.h"
#include "book/Book.h"

namespace lib {

// ---------------------------------------------------------------- 列宽约定
// showInfo / printTableHeader 共用这套列宽，保证表格对齐
static const int kColIsbn = 15;
static const int kColTitle = 24;
static const int kColType = 10;
static const int kColPub = 16;
static const int kColPrice = 8;
static const int kColNum = 4;

static const char* kLineChar = "--------------------------------------------------------------------------";

// ---------------------------------------------------------------- 构造/析构
Resource::Resource(const std::string& isbn,
                   const std::string& title,
                   const std::string& publisher,
                   double price,
                   int total,
                   const char* intro)
    : isbn_(isbn),
      title_(title),
      publisher_(publisher),
      price_(price),
      total_(total < 0 ? 0 : total),
      available_(total < 0 ? 0 : total),
      intro_(nullptr) {
    setIntro(intro);
}

// 拷贝构造：不能只写 intro_ = other.intro_（那是浅拷贝，两个对象指向同一块内存，
// 析构时会 delete 两次直接崩溃）。必须重新申请一块内存再把内容拷过来。
Resource::Resource(const Resource& other)
    : isbn_(other.isbn_),
      title_(other.title_),
      publisher_(other.publisher_),
      price_(other.price_),
      total_(other.total_),
      available_(other.available_),
      intro_(nullptr) {
    setIntro(other.intro_);
}

// 拷贝赋值：三步——先防自赋值，再释放自己原有的内存，最后按对方内容重新申请
Resource& Resource::operator=(const Resource& other) {
    if (this == &other) return *this;   // 自赋值保护，否则下面 delete 会把源数据也删掉
    isbn_ = other.isbn_;
    title_ = other.title_;
    publisher_ = other.publisher_;
    price_ = other.price_;
    total_ = other.total_;
    available_ = other.available_;
    setIntro(other.intro_);             // setIntro 内部先 delete[] 旧内存再申请新的
    return *this;
}

// 移动构造：直接把对方的指针接过来，再把对方置空，避免多一次内存分配
Resource::Resource(Resource&& other) noexcept
    : isbn_(std::move(other.isbn_)),
      title_(std::move(other.title_)),
      publisher_(std::move(other.publisher_)),
      price_(other.price_),
      total_(other.total_),
      available_(other.available_),
      intro_(other.intro_) {
    other.intro_ = nullptr;
    other.price_ = 0.0;
    other.total_ = 0;
    other.available_ = 0;
}

Resource& Resource::operator=(Resource&& other) noexcept {
    if (this == &other) return *this;
    delete[] intro_;
    isbn_ = std::move(other.isbn_);
    title_ = std::move(other.title_);
    publisher_ = std::move(other.publisher_);
    price_ = other.price_;
    total_ = other.total_;
    available_ = other.available_;
    intro_ = other.intro_;
    other.intro_ = nullptr;
    other.price_ = 0.0;
    other.total_ = 0;
    other.available_ = 0;
    return *this;
}

Resource::~Resource() {
    delete[] intro_;   // 与 setIntro 中的 new[] 配对
    intro_ = nullptr;
}

void Resource::setIntro(const char* v) {
    delete[] intro_;
    intro_ = nullptr;
    if (v == nullptr) return;
    size_t len = std::strlen(v);
    if (len == 0) return;
    intro_ = new char[len + 1];
    std::memcpy(intro_, v, len + 1);
}

// ---------------------------------------------------------------- 藏量维护
bool Resource::increaseCopies(int n) {
    if (n <= 0) return false;
    total_ += n;
    available_ += n;
    return true;
}

bool Resource::decreaseCopies(int n) {
    if (n <= 0) return false;
    // 已经借出去的书不能从馆藏里减掉，否则数据自相矛盾
    if (total_ - n < total_ - available_) return false;
    total_ -= n;
    if (available_ > total_) available_ = total_;
    return true;
}

// ---------------------------------------------------------------- 库存动作
bool Resource::canBorrow() const { return available_ > 0; }

void Resource::takeOne() {
    if (available_ > 0) --available_;
}

void Resource::giveOne() {
    if (available_ < total_) ++available_;
}

bool Resource::hasDueDate() const { return true; }

bool Resource::supportsCopies() const { return true; }

void Resource::applyAvailability(int n) {
    int v = (n < 0) ? 0 : n;
    if (v > total_) v = total_;
    available_ = v;
}

// ---------------------------------------------------------------- 输出
void Resource::printTableHeader(std::ostream& os) {
    os << padRight("书号", kColIsbn) << " "
       << padRight("书名", kColTitle) << " "
       << padRight("类型", kColType) << " "
       << padRight("出版社", kColPub) << " "
       << padLeft("价格", kColPrice) << " "
       << padLeft("馆藏", kColNum) << " "
       << padLeft("可借", kColNum) << " "
       << "附加信息\n";
    os << kLineChar << "\n";
}

void Resource::printBaseRow(std::ostream& os) const {
    os << padRight(isbn_, kColIsbn) << " "
       << padRight(title_, kColTitle) << " "
       << padRight(typeName(), kColType) << " "
       << padRight(publisher_, kColPub) << " "
       << padLeft(formatMoney(price_), kColPrice) << " "
       << padLeft(std::to_string(total_), kColNum) << " "
       << padLeft(std::to_string(available_), kColNum) << " ";
}

std::string Resource::serializeBase() const {
    std::ostringstream oss;
    oss << safeField(isbn_) << kFieldSep
        << safeField(title_) << kFieldSep
        << safeField(publisher_) << kFieldSep
        << formatMoney(price_) << kFieldSep
        << total_ << kFieldSep
        << available_;
    return oss.str();
}

// ---------------------------------------------------------------- 静态工厂
Resource* Resource::fromLine(const std::string& line) {
    std::vector<std::string> f = splitFields(line);
    // 一行至少要有：类型 + 6 个基类字段 + 2 个派生字段
    if (f.size() < 9) return nullptr;

    const std::string& tag = f[0];
    const std::string& isbn = f[1];
    const std::string& title = f[2];
    const std::string& pub = f[3];
    double price = std::atof(f[4].c_str());
    int total = std::atoi(f[5].c_str());
    int available = std::atoi(f[6].c_str());
    const std::string& extra1 = f[7];
    const std::string& extra2 = f[8];
    std::string intro = (f.size() > 9) ? f[9] : std::string();

    // 第一列是类型标签，决定 new 哪个派生类；新旧两种标签都接受，
    // 以防读到重构前用英文标签写过的数据文件。
    Resource* r = nullptr;
    if (tag == "图书" || tag == "BOOK") {
        int pages = std::atoi(extra2.c_str());
        r = new Book(isbn, title, pub, price, total, extra1, pages, intro.c_str());
    } else if (tag == "杂志" || tag == "MAG") {
        r = new Magazine(isbn, title, pub, price, total, extra1, extra2, intro.c_str());
    } else if (tag == "电子" || tag == "EBOOK") {
        double sizeMb = std::atof(extra2.c_str());
        r = new EBook(isbn, title, pub, price, extra1, sizeMb, intro.c_str());
    } else {
        return nullptr;   // 未知类型标签，跳过该行
    }
    // 文件里记录的 available 才是真实值（构造时被设成了 total）
    r->applyAvailability(available);
    return r;
}

std::ostream& operator<<(std::ostream& os, const Resource& r) {
    r.showInfo(os);
    return os;
}

} // namespace lib
