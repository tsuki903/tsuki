#include "library/Common.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <limits>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace lib {

// 输出被重定向到文件/管道时，控制台 API 没有意义，跳过清屏和“按回车继续”
static bool isConsoleOutput() {
#ifdef _WIN32
    return _isatty(_fileno(stdout)) != 0;
#else
    return isatty(fileno(stdout)) != 0;
#endif
}

// ============================================================ Date
Date::Date() : y_(1970), m_(1), d_(1) {}

Date::Date(int y, int m, int d) : y_(y), m_(m), d_(d) {}

static bool isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int daysInMonth(int y, int m) {
    static const int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && isLeapYear(y)) return 29;
    if (m < 1 || m > 12) return 0;
    return kDays[m - 1];
}

// 天数换算采用 Howard Hinnant 的 civil_from_days / days_from_civil 算法，
// 好处是不依赖 time_t、不受时区和 2038 问题影响。
long long Date::toDays() const {
    int y = y_;
    int m = m_;
    y -= (m <= 2) ? 1 : 0;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = static_cast<unsigned>(y - static_cast<int>(era) * 400);
    unsigned doy = static_cast<unsigned>((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d_ - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097LL + static_cast<long long>(doe) - 719468LL;
}

Date Date::fromDays(long long z) {
    z += 719468LL;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = static_cast<unsigned>(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = static_cast<long long>(yoe) + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    unsigned d = doy - (153 * mp + 2) / 5 + 1;
    unsigned m = mp + (mp < 10 ? 3 : -9);
    y += (m <= 2) ? 1 : 0;
    return Date(static_cast<int>(y), static_cast<int>(m), static_cast<int>(d));
}

Date Date::today() {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    return Date(tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
}

std::string Date::toString() const {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y_, m_, d_);
    return std::string(buf);
}

bool Date::parse(const std::string& s, Date& out) {
    // 严格匹配 yyyy-mm-dd
    if (s.size() != 10) return false;
    if (s[4] != '-' || s[7] != '-') return false;
    for (size_t i = 0; i < s.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    int y = std::atoi(s.substr(0, 4).c_str());
    int m = std::atoi(s.substr(5, 2).c_str());
    int d = std::atoi(s.substr(8, 2).c_str());
    if (y < 1900 || y > 2999) return false;
    if (m < 1 || m > 12) return false;
    if (d < 1 || d > daysInMonth(y, m)) return false;
    out = Date(y, m, d);
    return true;
}

Date Date::addDays(int n) const {
    return fromDays(toDays() + n);
}

std::ostream& operator<<(std::ostream& os, const Date& d) {
    os << d.toString();
    return os;
}

// ============================================================ 字符串工具
std::string trim(const std::string& s) {
    size_t b = 0;
    size_t e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::string repeat(char c, int n) {
    if (n <= 0) return std::string();
    return std::string(static_cast<size_t>(n), c);
}

bool containsSep(const std::string& s) {
    return s.find(kFieldSep) != std::string::npos;
}

// 简易 UTF-8 解码：返回该字符占用的字节数，并给出它的码点
static size_t utf8CharLen(const std::string& s, size_t i, unsigned& cp) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) { cp = c; return 1; }
    if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
        cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
        return 2;
    }
    if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) {
        cp = ((c & 0x0Fu) << 12) |
             ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 6) |
             (static_cast<unsigned char>(s[i + 2]) & 0x3Fu);
        return 3;
    }
    if ((c & 0xF8) == 0xF0 && i + 3 < s.size()) {
        cp = ((c & 0x07u) << 18) |
             ((static_cast<unsigned char>(s[i + 1]) & 0x3Fu) << 12) |
             ((static_cast<unsigned char>(s[i + 2]) & 0x3Fu) << 6) |
             (static_cast<unsigned char>(s[i + 3]) & 0x3Fu);
        return 4;
    }
    cp = c;
    return 1;
}

int displayWidth(const std::string& s) {
    int w = 0;
    size_t i = 0;
    while (i < s.size()) {
        unsigned cp = 0;
        size_t len = utf8CharLen(s, i, cp);
        // CJK 统一表意文字、全角标点等按 2 列估算
        if ((cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) ||
            (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) ||
            (cp >= 0xFE30 && cp <= 0xFE6F) || (cp >= 0xFF00 && cp <= 0xFF60) ||
            (cp >= 0xFFE0 && cp <= 0xFFE6)) {
            w += 2;
        } else {
            w += 1;
        }
        i += len;
    }
    return w;
}

std::string padRight(const std::string& s, int width) {
    int w = displayWidth(s);
    if (w >= width) return s;
    return s + repeat(' ', width - w);
}

std::string padLeft(const std::string& s, int width) {
    int w = displayWidth(s);
    if (w >= width) return s;
    return repeat(' ', width - w) + s;
}

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == kFieldSep) {
            out.push_back(cur);
            cur.clear();
        } else if (line[i] != '\r') {
            cur.push_back(line[i]);
        }
    }
    out.push_back(cur);
    return out;
}

std::string safeField(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] == kFieldSep || out[i] == '\n' || out[i] == '\r') out[i] = ' ';
    }
    return out;
}

std::string formatMoney(double v) {    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.2f", v);
    return std::string(buf);
}

// ============================================================ ISBN 校验
bool isValidIsbn(const std::string& isbn) {
    if (isbn.empty()) return false;
    for (size_t i = 0; i < isbn.size(); ++i) {
        char c = isbn[i];
        if (std::isdigit(static_cast<unsigned char>(c))) continue;
        // 10 位 ISBN 的最后一位允许是 X
        if (i == 9 && isbn.size() == 10 && (c == 'X' || c == 'x')) continue;
        return false;
    }
    if (isbn.size() == 13) {
        // ISBN-13：奇数位权重 1、偶数位权重 3，加权和必须能被 10 整除
        int sum = 0;
        for (int i = 0; i < 13; ++i) {
            int d = isbn[i] - '0';
            sum += (i % 2 == 0) ? d : d * 3;
        }
        return sum % 10 == 0;
    }
    if (isbn.size() == 10) {
        // ISBN-10：sum( (10-i) * digit ) 必须能被 11 整除
        int sum = 0;
        for (int i = 0; i < 10; ++i) {
            int d = (isbn[i] == 'X' || isbn[i] == 'x') ? 10 : (isbn[i] - '0');
            sum += (10 - i) * d;
        }
        return sum % 11 == 0;
    }
    return false;
}

// ============================================================ 控制台
void initConsole() {
#ifdef _WIN32
    // 源码与运行时字符串统一为 UTF-8，这里把控制台的输入/输出代码页也切到 65001
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
}

void clearScreen() {
    if (!isConsoleOutput()) return;
#ifdef _WIN32
    // 不用 system("cls")，避免拉起 cmd 造成闪烁和代码页被重置
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (h != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(h, &info)) {
        DWORD size = info.dwSize.X * info.dwSize.Y;
        DWORD written = 0;
        COORD home = {0, 0};
        FillConsoleOutputCharacterA(h, ' ', size, home, &written);
        FillConsoleOutputAttribute(h, info.wAttributes, size, home, &written);
        SetConsoleCursorPosition(h, home);
        return;
    }
#else
    std::cout << "\033[2J\033[H";
#endif
}

void pauseScreen() {
    if (!isConsoleOutput()) return;
    std::cout << "\n按回车继续...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

std::string readLine(const std::string& prompt, bool allowEmpty) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            // 输入流已结束（例如重定向输入读完），返回空串让上层安全退出
            std::cin.clear();
            return std::string();
        }
        std::string t = trim(line);
        if (!t.empty() || allowEmpty) return t;
        std::cout << "  ! 输入不能为空，请重新输入。\n";
    }
}

int readInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return lo;   // 输入结束：返回下界（菜单的下界通常是 0，即退出）
        }
        std::string t = trim(line);
        if (t.empty()) {
            std::cout << "  ! 请输入 " << lo << " ~ " << hi << " 之间的整数。\n";
            continue;
        }
        bool ok = true;
        size_t i = 0;
        if (t[0] == '-' || t[0] == '+') i = 1;
        if (i >= t.size()) ok = false;
        for (size_t k = i; ok && k < t.size(); ++k) {
            if (!std::isdigit(static_cast<unsigned char>(t[k]))) ok = false;
        }
        if (!ok) {
            std::cout << "  ! \"" << t << "\" 不是合法整数，请重新输入。\n";
            continue;
        }
        long v = std::strtol(t.c_str(), nullptr, 10);
        if (v < lo || v > hi) {
            std::cout << "  ! 超出范围，请输入 " << lo << " ~ " << hi << " 之间的整数。\n";
            continue;
        }
        return static_cast<int>(v);
    }
}

double readDouble(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return 0.0;
        }
        std::string t = trim(line);
        if (t.empty()) {
            std::cout << "  ! 请输入一个不小于 0 的数字。\n";
            continue;
        }
        char* end = nullptr;
        double v = std::strtod(t.c_str(), &end);
        if (end == nullptr || *end != '\0' || v < 0.0) {
            std::cout << "  ! \"" << t << "\" 不是合法金额，请重新输入。\n";
            continue;
        }
        return v;
    }
}

bool readYesNo(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return false;
        }
        std::string t = trim(line);
        if (t == "y" || t == "Y" || t == "yes" || t == "是") return true;
        if (t == "n" || t == "N" || t == "no" || t == "否") return false;
        std::cout << "  ! 请输入 y 或 n。\n";
    }
}

Date readDate(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return Date::today();
        }
        Date d;
        if (Date::parse(trim(line), d)) return d;
        std::cout << "  ! 日期格式应为 yyyy-mm-dd，例如 2026-11-01，请重新输入。\n";
    }
}

} // namespace lib
