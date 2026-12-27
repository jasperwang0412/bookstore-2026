#pragma once
#include <string>
#include <vector>
#include <map>

#include "common/constants.hpp"
#include "common/types.hpp"
#include "common/utils.hpp"
#include "session/session_manager.hpp"
#include "account/account_service.hpp"
#include "book/book_service.hpp"
#include "finance/finance_manager.hpp"
#include "audit/audit_logger.hpp"

class Bookstore {
    SessionManager session_;
    AccountService account_;
    BookService    book_;
    FinanceManager finance_;
    AuditLogger    audit_;

    bool parseParams(const std::vector<std::string>& args,
                     std::map<std::string, std::string>& params) const;

    void handleSu(const std::vector<std::string>& p);
    void handleLogout(const std::vector<std::string>& p);
    void handleRegister(const std::vector<std::string>& p);
    void handlePasswd(const std::vector<std::string>& p);
    void handleUseradd(const std::vector<std::string>& p);
    void handleDelete(const std::vector<std::string>& p);

    void handleSelect(const std::vector<std::string>& p);
    void handleModify(const std::vector<std::string>& p);
    void handleImport(const std::vector<std::string>& p);
    void handleBuy(const std::vector<std::string>& p);
    void handleShow(const std::vector<std::string>& p);
    void handleReport(const std::vector<std::string>& p);
    void handleLog(const std::vector<std::string>& p);

public:
    Bookstore();
    void run();
};