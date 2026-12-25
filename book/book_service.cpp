#include "book/book_service.hpp"
#include "common/constants.hpp"
#include "common/utils.hpp"
#include <cstring>
#include <algorithm>

std::string BookService::kwKey(const std::string& seg, const std::string& isbn) {
    return seg + "\t" + isbn;
}

void BookService::eraseKeywordsFromIndex(const std::string& keyword,
                                         const std::string& isbn) {
    if (keyword.empty()) return;
    std::vector<std::string> segs;
    if (!splitAndCheckKeywords(keyword, segs, nullptr)) return;
    for (const auto& s : segs) {
        kwIndex_.erase(kwKey(s, isbn));
    }
}

void BookService::insertKeywordsToIndex(const std::string& keyword,
                                        const std::string& isbn) {
    if (keyword.empty()) return;
    std::vector<std::string> segs;
    if (!splitAndCheckKeywords(keyword, segs, nullptr)) return;
    for (const auto& s : segs) {
        kwIndex_.insert(kwKey(s, isbn), isbn);
    }
}

void BookService::init() {
    index_.load(cfg::BOOK_INDEX);
    kwIndex_.load(cfg::KW_INDEX);
}

std::optional<BookRecord> BookService::get(const std::string& isbn) {
    auto idx = index_.find(isbn);
    if (!idx) return std::nullopt;
    BookRecord b;
    if (!data_.readAt(*idx, &b)) return std::nullopt;
    return b;
}

void BookService::save(const BookRecord& b) {
    long idx = data_.append(&b);
    index_.insert(std::string(b.isbn), idx);
    saveIndex();
}

void BookService::saveIndex() {
    index_.save(cfg::BOOK_INDEX);
    kwIndex_.save(cfg::KW_INDEX);
}

void BookService::select(const std::string& isbn) {
    if (!get(isbn).has_value()) {
        BookRecord b;
        std::strncpy(b.isbn, isbn.c_str(), sizeof(b.isbn) - 1);
        save(b);
    }
}

bool BookService::modify(const std::map<std::string, std::string>& params,
                         std::string& selectedIsbn) {
    if (selectedIsbn.empty()) return false;

    auto opt = get(selectedIsbn);
    if (!opt) return false;

    BookRecord b = *opt;
    std::string newIsbn = selectedIsbn;
    std::string oldKeyword = b.keyword;

    for (const auto& kv : params) {
        const std::string& k = kv.first;
        const std::string& v = kv.second;

        if (k == "-ISBN") {
            if (v == selectedIsbn) return false;          // 不允许改回原值
            if (!isValidISBN(v)) return false;
            if (get(v).has_value()) return false;         // 新 ISBN 已存在
            newIsbn = v;
            std::memset(b.isbn, 0, sizeof(b.isbn));
            std::strncpy(b.isbn, v.c_str(), sizeof(b.isbn) - 1);
        } else if (k == "-name") {
            if (!isValidText(v)) return false;
            std::memset(b.name, 0, sizeof(b.name));
            std::strncpy(b.name, v.c_str(), sizeof(b.name) - 1);
        } else if (k == "-author") {
            if (!isValidText(v)) return false;
            std::memset(b.author, 0, sizeof(b.author));
            std::strncpy(b.author, v.c_str(), sizeof(b.author) - 1);
        } else if (k == "-keyword") {
            if (!isValidText(v)) return false;
            std::vector<std::string> segs;
            bool hasDup = false;
            if (!splitAndCheckKeywords(v, segs, &hasDup)) return false;
            if (hasDup) return false;                     // 关键词重复段非法
            std::memset(b.keyword, 0, sizeof(b.keyword));
            std::strncpy(b.keyword, v.c_str(), sizeof(b.keyword) - 1);
        } else if (k == "-price") {
            if (!isValidPrice(v)) return false;
            double p = 0.0;
            try { p = std::stod(v); } catch (...) { return false; }
            if (p < 0.0) return false;
            b.price = p;
        } else {
            return false;
        }
    }

    // 关键词索引同步：先删旧段，再插新段（如果 ISBN 也改了，要用新/旧 ISBN 分别处理）
    if (oldKeyword != std::string(b.keyword) || newIsbn != selectedIsbn) {
        eraseKeywordsFromIndex(oldKeyword, selectedIsbn);
        insertKeywordsToIndex(std::string(b.keyword), newIsbn);
    }

    if (newIsbn != selectedIsbn) {
        index_.erase(selectedIsbn);
        selectedIsbn = newIsbn;
    }

    save(b);
    return true;
}

std::vector<BookRecord> BookService::show(const std::map<std::string, std::string>& filters) {
    std::vector<BookRecord> res;

    // 只有 -keyword 时优先走 kwIndex_，避免全表读盘
    if (filters.size() == 1 && filters.count("-keyword")) {
        const std::string& kw = filters.begin()->second;
        if (kw.find('|') != std::string::npos) return res;

        std::string prefix = kw + "\t";
        kwIndex_.traverse([&](const std::string& key, const std::string& isbn) {
            if (key.compare(0, prefix.size(), prefix) == 0) {
                auto b = get(isbn);
                if (b) res.push_back(*b);
            }
        });

        std::sort(res.begin(), res.end(), [](const BookRecord& a, const BookRecord& b) {
            return std::string(a.isbn) < std::string(b.isbn);
        });
        return res;
    }

    // 其他情况（无参数 / ISBN / name / author）：遍历主索引，按 ISBN 升序自然产出
    index_.traverse([&](const std::string& isbn, long off) {
        BookRecord b;
        if (!data_.readAt(off, b)) return;

        if (!filters.empty()) {
            auto it = filters.begin();
            const std::string& k = it->first;
            const std::string& v = it->second;

            if (k == "-ISBN") {
                if (std::string(b.isbn).find(v) == std::string::npos) return;
            } else if (k == "-name") {
                if (std::string(b.name).find(v) == std::string::npos) return;
            } else if (k == "-author") {
                if (std::string(b.author).find(v) == std::string::npos) return;
            } else if (k == "-keyword") {
                std::vector<std::string> segs;
                if (!splitAndCheckKeywords(b.keyword, segs, nullptr)) return;
                if (std::find(segs.begin(), segs.end(), v) == segs.end()) return;
            } else {
                return;
            }
        }
        res.push_back(b);
    });

    return res;
}

bool BookService::importBook(const std::string& isbn, int qty, double cost) {
    if (isbn.empty() || qty <= 0 || cost <= 0.0) return false;

    auto opt = get(isbn);
    if (!opt) return false;

    BookRecord b = *opt;
    b.stock += qty;
    save(b);
    return true;
}

std::optional<double> BookService::buy(const std::string& isbn, int qty) {
    if (isbn.empty() || qty <= 0) return std::nullopt;

    auto opt = get(isbn);
    if (!opt) return std::nullopt;
    if (opt->stock < qty) return std::nullopt;

    BookRecord b = *opt;
    b.stock -= qty;
    double total = b.price * qty;
    save(b);
    return total;
}