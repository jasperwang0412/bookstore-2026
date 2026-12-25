#pragma once
#include <string>
#include <vector>
#include <map>
#include <optional>
#include "common/constants.hpp"
#include "common/types.hpp"
#include "storage/flat_file.hpp"
#include "storage/block_list.hpp"

class BookService {
    BlockList<std::string, long>        index_;    // ISBN -> 记录下标
    BlockList<std::string, std::string> kwIndex_;  // "关键词段\tISBN" -> ISBN
    FlatFile                            data_;

    static std::string kwKey(const std::string& seg, const std::string& isbn);
    void eraseKeywordsFromIndex(const std::string& keyword, const std::string& isbn);
    void insertKeywordsToIndex(const std::string& keyword, const std::string& isbn);

public:
    BookService() : data_(cfg::BOOK_FILE, sizeof(BookRecord)) {}

    void init();
    std::optional<BookRecord> get(const std::string& isbn);
    void save(const BookRecord& b);
    void saveIndex();

    void select(const std::string& isbn);

    bool modify(const std::map<std::string, std::string>& params,
                std::string& selectedIsbn);

    // 今日新增
    bool importBook(const std::string& isbn, int qty, double cost);
    std::optional<double> buy(const std::string& isbn, int qty);

    std::vector<BookRecord> show(const std::map<std::string, std::string>& filters);
};