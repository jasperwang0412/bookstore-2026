#pragma once
#include <cstring>
#include <cstdint>

struct UserRecord {
    char user_id[32];
    char password[32];
    char username[32];
    int  privilege;

    UserRecord() {
        std::memset(this, 0, sizeof(*this));
    }
};

struct BookRecord {
    char   isbn[24];
    char   name[64];
    char   author[64];
    char   keyword[64];      // 多个关键词以 '|' 分隔
    double price;
    int    stock;

    BookRecord() {
        std::memset(this, 0, sizeof(*this));
    }
};

struct FinanceRecord {
    int64_t txid;
    int32_t type;            // 1 表示支出，2 表示收入
    char    isbn[24];
    int32_t quantity;
    double  amount;

    FinanceRecord() {
        std::memset(this, 0, sizeof(*this));
    }
};

struct AuditRecord {
    int64_t log_id;
    char    operator_id[32];
    int32_t privilege;
    char    action[32];
    char    detail[96];

    AuditRecord() {
        std::memset(this, 0, sizeof(*this));
    }
};