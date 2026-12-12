#pragma once
#include <cstdio>
#include <ctime>
#include <sstream>
#include <string>

struct Date {
    int year  = 2000;
    int month = 1;
    int day   = 1;

    Date() = default;
    Date(int y, int m, int d) : year(y), month(m), day(d) {}

    static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

    static int daysInMonth(int y, int m) {
        static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return (m == 2 && isLeap(y)) ? 29 : days[m - 1];
    }

    bool isValid() const {
        return year >= 1900 && year <= 9999 && month >= 1 && month <= 12 &&
               day >= 1 && day <= daysInMonth(year, month);
    }

    long toDays() const {
        int y = year - (month <= 2 ? 1 : 0);
        long era = (y >= 0 ? y : y - 399) / 400;
        unsigned yoe = static_cast<unsigned>(y - era * 400);
        unsigned mp  = static_cast<unsigned>(month > 2 ? month - 3 : month + 9);
        unsigned doy = (153 * mp + 2) / 5 + static_cast<unsigned>(day) - 1;
        unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + static_cast<long>(doe) - 719468;
    }

    static Date fromDays(long z) {
        z += 719468;
        long era = (z >= 0 ? z : z - 146096) / 146097;
        unsigned doe = static_cast<unsigned>(z - era * 146097);
        unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        long y = static_cast<long>(yoe) + era * 400;
        unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        unsigned mp  = (5 * doy + 2) / 153;
        unsigned d   = doy - (153 * mp + 2) / 5 + 1;
        unsigned m   = mp < 10 ? mp + 3 : mp - 9;
        return Date(static_cast<int>(y + (m <= 2 ? 1 : 0)), static_cast<int>(m), static_cast<int>(d));
    }

    Date addDays(int n) const { return fromDays(toDays() + n); }

    std::string toString() const {
        char buf[16];
        std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", year, month, day);
        return buf;
    }

    static bool parse(const std::string& text, Date& out) {
        std::istringstream in(text);
        int a, b, c;
        char s1, s2;
        if (!(in >> a >> s1 >> b >> s2 >> c)) return false;
        std::string rest;
        if (in >> rest) return false;
        if ((s1 != '-' && s1 != '/') || s2 != s1) return false;
        Date d;
        if (a > 31)      d = Date(a, b, c);
        else if (c > 31) d = Date(c, b, a);
        else return false;
        if (!d.isValid()) return false;
        out = d;
        return true;
    }

    static Date today() {
        std::time_t t = std::time(nullptr);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        return Date(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    }
};

inline bool operator==(const Date& a, const Date& b) { return a.toDays() == b.toDays(); }
inline bool operator!=(const Date& a, const Date& b) { return !(a == b); }
inline bool operator<(const Date& a, const Date& b)  { return a.toDays() < b.toDays(); }
inline bool operator<=(const Date& a, const Date& b) { return a.toDays() <= b.toDays(); }
inline bool operator>(const Date& a, const Date& b)  { return b < a; }
inline bool operator>=(const Date& a, const Date& b) { return b <= a; }

inline int nightsBetween(const Date& checkIn, const Date& checkOut) {
    return static_cast<int>(checkOut.toDays() - checkIn.toDays());
}
