#pragma once
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

inline std::string money(double amount) {
    double rounded = std::round(amount * 100.0) / 100.0;
    bool negative = rounded < 0;
    if (negative) rounded = -rounded;
    std::ostringstream out;
    out << std::fixed << std::setprecision(rounded == std::floor(rounded) ? 0 : 2) << rounded;
    std::string text = out.str();
    size_t dot = text.find('.');
    std::string whole = text.substr(0, dot);
    std::string rest = dot == std::string::npos ? "" : text.substr(dot);
    for (int i = static_cast<int>(whole.size()) - 3; i > 0; i -= 3) whole.insert(static_cast<size_t>(i), ",");
    return (negative ? "-" : "") + whole + rest;
}
