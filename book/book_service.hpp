#pragma once
#include <string>
#include <vector>
#include <map>
#include <optional>
#include "common/types.hpp"
#include "storage/flat_file.hpp"
#include "storage/block_list.hpp"

class BookService {
    BlockList<std::string, long>        index_;    // ISBN -> book_isbn.dat 记录下标
    BlockList<std::string, std::string> kwIndex_;  // "关键词段\tISBN" -> ISBN
    FlatFile                            data_;

    BookService() : data_("book_isbn.dat", sizeof(BookRecord)) {}
    static std::string kwKey(const std::string& seg, const std::string& isbn);
    void eraseKeywordsFromIndex(const std::string& keyword, const std::string& isbn);
    void insertKeywordsToIndex(const std::string& keyword, const std::string& isbn);

public:
    BookService() : data_("book_isbn.dat", sizeof(BookRecord)) {}

    void init();
    std::optional<BookRecord> get(const std::string& isbn);
    void save(const BookRecord& b);
    void saveIndex();

    // 选中图书；若不存在则创建仅含 ISBN 的新记录
    void select(const std::string& isbn);

    // 修改当前选中图书；成功返回 true，失败返回 false
    bool modify(const std::map<std::string, std::string>& params,
                std::string& selectedIsbn);

    // 按单条件检索；无过滤条件返回全部
    std::vector<BookRecord> show(const std::map<std::string, std::string>& filters);
};