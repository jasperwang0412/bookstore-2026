#pragma once
#include <vector>
#include <string>
#include <cstring>
#include "common/types.hpp"

// 每一层登录会话的上下文
struct SessionContext {
    char user_id[32];
    int  privilege;
    char selected_isbn[24];

    SessionContext() {
        std::memset(this, 0, sizeof(*this));
    }
};

class SessionManager {
    std::vector<SessionContext> stack_;

public:
    int currentPrivilege() const {
        if (stack_.empty()) return 0;          // 未登录视为游客 0
        return stack_.back().privilege;
    }

    std::string currentUserId() const {
        if (stack_.empty()) return "";
        return std::string(stack_.back().user_id);
    }

    std::string selectedIsbn() const {
        if (stack_.empty()) return "";
        return std::string(stack_.back().selected_isbn);
    }

    void setSelectedIsbn(const std::string& isbn) {
        if (stack_.empty()) return;
        std::memset(stack_.back().selected_isbn, 0,
                    sizeof(stack_.back().selected_isbn));
        std::strncpy(stack_.back().selected_isbn, isbn.c_str(),
                     sizeof(stack_.back().selected_isbn) - 1);
    }

    void clearSelectedIsbn() {
        if (stack_.empty()) return;
        std::memset(stack_.back().selected_isbn, 0,
                    sizeof(stack_.back().selected_isbn));
    }

    void push(const UserRecord& u) {
        SessionContext ctx;
        std::strncpy(ctx.user_id, u.user_id, sizeof(ctx.user_id) - 1);
        ctx.privilege = u.privilege;
        // selected_isbn 初始为空
        stack_.push_back(ctx);
    }

    bool pop() {
        if (stack_.empty()) return false;
        stack_.pop_back();
        return true;
    }

    bool isUserLoggedIn(const std::string& id) const {
        for (const auto& ctx : stack_) {
            if (id == ctx.user_id) return true;
        }
        return false;
    }

    bool empty() const {
        return stack_.empty();
    }
};