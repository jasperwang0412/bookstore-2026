#pragma once
#include <string>
#include <vector>
#include <cctype>
#include <climits>
#include <algorithm>

// UserID / Password：字母、数字、下划线，长度 1~30
inline bool isValidId(const std::string& s) {
    if (s.empty() || s.size() > 30) return false;
    for (char c : s) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
    }
    return true;
}
inline bool isValidPassword(const std::string& s) {
    return isValidId(s);
}

// Username：除不可见字符以外 ASCII，长度 1~30
inline bool isValidUsername(const std::string& s) {
    if (s.empty() || s.size() > 30) return false;
    for (unsigned char c : s) {
        if (c < 32 || c > 126) return false;
    }
    return true;
}

// ISBN：ASCII，长度 1~20
inline bool isValidISBN(const std::string& s) {
    if (s.empty() || s.size() > 20) return false;
    for (unsigned char c : s) {
        if (c < 32 || c > 126) return false;
    }
    return true;
}

// BookName / Author / Keyword：除不可见字符和英文双引号以外 ASCII，长度 <= 60
inline bool isValidText(const std::string& s, size_t maxLen = 60) {
    if (s.size() > maxLen) return false;
    for (unsigned char c : s) {
        if (c < 32 || c > 126 || c == '"') return false;
    }
    return true;
}

// Quantity / Count：纯数字，最大长度 10，<= INT_MAX
inline bool isValidQuantity(const std::string& s, size_t maxLen = 10) {
    if (s.empty() || s.size() > maxLen) return false;
    long long v = 0;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        v = v * 10 + (c - '0');
        if (v > INT_MAX) return false;
    }
    return true;
}

// Price / TotalCost：整数，或带 1~2 位小数的十进制数；
inline bool isValidPrice(const std::string& s, size_t maxLen = 13) {
    if (s.empty() || s.size() > maxLen) return false;

    size_t dot = s.find('.');
    if (dot == std::string::npos) {
        // 纯整数：至少一位数字，且全部是数字
        for (char c : s) {
            if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        }
        return true;
    }

    if (s.find('.', dot + 1) != std::string::npos) return false; // 多个点
    if (dot == 0) return false;                                  // 缺整数部分，如 .12

    size_t fracLen = s.size() - dot - 1;
    if (fracLen < 1 || fracLen > 2) return false;                // 小数必须 1~2 位

    for (size_t i = 0; i < s.size(); ++i) {
        if (i == dot) continue;
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

// 去掉首尾空格
inline std::string trim(const std::string& s) {
    size_t l = s.find_first_not_of(' ');
    if (l == std::string::npos) return "";
    size_t r = s.find_last_not_of(' ');
    std::string res = s.substr(l, r - l + 1);
    if (!res.empty() && res.back() == '\r') res.pop_back();
    return res;
}

// 引号感知分词：双引号内空格不切分，未配对返回空 vector
// 引号感知分词：只有 -name= / -author= / -keyword= 支持双引号包裹
inline std::vector<std::string> tokenize(const std::string& s) {
    std::vector<std::string> res;
    std::string cur;
    bool inQuote = false;

    for (char c : s) {
        if (c == '"' && !inQuote && !cur.empty() && cur.back() == '=') {
            bool isQuotedKey = false;
            if (cur.size() >= 6 && cur.compare(cur.size() - 6, 6, "-name=") == 0)
                isQuotedKey = true;
            if (cur.size() >= 8 && cur.compare(cur.size() - 8, 8, "-author=") == 0)
                isQuotedKey = true;
            if (cur.size() >= 9 && cur.compare(cur.size() - 9, 9, "-keyword=") == 0)
                isQuotedKey = true;

            if (isQuotedKey) inQuote = true;
            cur += c;
        } else if (c == '"' && inQuote) {
            inQuote = false;
            cur += c;
        } else if (c == ' ' && !inQuote) {
            if (!cur.empty()) {
                res.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }

    if (inQuote) return {};
    if (!cur.empty()) res.push_back(cur);
    return res;
}

// 按 '|' 拆分关键词，禁止空段
inline bool splitAndCheckKeywords(const std::string& s,
                                  std::vector<std::string>& out,
                                  bool* hasDup = nullptr) {
    out.clear();
    std::string cur;

    for (char c : s) {
        if (c == '|') {
            if (cur.empty()) return false;
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }

    if (cur.empty()) return false;
    out.push_back(cur);

    if (hasDup) {
        std::vector<std::string> sorted = out;
        std::sort(sorted.begin(), sorted.end());
        *hasDup = (std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end());
    }
    return true;
}