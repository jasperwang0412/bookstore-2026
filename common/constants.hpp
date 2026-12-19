#pragma once
#include <string>

namespace cfg {
    
    constexpr int BLOCK_CAPACITY = 200; // 块状链表每块容量

    // 9 个持久化文件
    inline const std::string ACCOUNT_FILE   = "account.dat";
    inline const std::string ACCOUNT_INDEX  = "account.idx";

    inline const std::string BOOK_FILE      = "book_isbn.dat";
    inline const std::string BOOK_INDEX     = "book_isbn.idx";
    inline const std::string KW_INDEX       = "index_keyword.idx";

    inline const std::string FINANCE_FILE   = "finance.dat";
    inline const std::string FINANCE_META   = "finance_meta.dat";

    inline const std::string AUDIT_FILE     = "audit_log.dat";
    inline const std::string AUDIT_META     = "log_meta.dat";
}