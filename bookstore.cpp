#include "bookstore.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstring>

Bookstore::Bookstore() {
    account_.init();
    book_.init();
}

bool Bookstore::parseParams(const std::vector<std::string>& args,
                            std::map<std::string, std::string>& params) const {
    for (const auto& a : args) {
        size_t eq = a.find('=');
        if (eq == std::string::npos) return false;

        std::string k = a.substr(0, eq);
        std::string v = a.substr(eq + 1);
        if (v.empty()) return false;

        bool lq = v.front() == '"';
        bool rq = v.back() == '"';

        // 带引号的字段：-name / -author / -keyword
        if (k == "-name" || k == "-author" || k == "-keyword") {
            if (!lq || !rq || v.size() < 2) return false;
            v = v.substr(1, v.size() - 2);
            if (v.empty()) return false;
        }
        // 不带引号的字段：-ISBN / -price
        else if (k == "-ISBN" || k == "-price") {
            if (lq || rq) return false;
        } else {
            return false;
        }

        if (params.count(k)) return false;
        params[k] = v;
    }
    return true;
}

void Bookstore::run() {
    std::string line;
    while (std::getline(std::cin, line)) {
        line = trim(line);
        if (line.empty()) continue;

        std::string trimmed = trim(line);
        if (trimmed.empty()) continue;

        auto parts = tokenize(trimmed);
        if (parts.empty()) {
            std::cout << "Invalid\n";
            continue;
        }
        const std::string& cmd = parts[0];
        try {
            if (cmd == "quit" || cmd == "exit") {
                if (parts.size() == 1) break;
                std::cout << "Invalid\n";
                continue;
            }
            else if (cmd == "su")       handleSu(parts);
            else if (cmd == "logout")   handleLogout(parts);
            else if (cmd == "register") handleRegister(parts);
            else if (cmd == "passwd")   handlePasswd(parts);
            else if (cmd == "useradd")  handleUseradd(parts);
            else if (cmd == "delete")   handleDelete(parts);
            else if (cmd == "select")   handleSelect(parts);
            else if (cmd == "modify")   handleModify(parts);
            else if (cmd == "import")   handleImport(parts);
            else if (cmd == "buy")      handleBuy(parts);
            else if (cmd == "show")     handleShow(parts);
            else if (cmd == "log")      handleLog(parts);
            else if (cmd == "report")   handleReport(parts);
            else std::cout << "Invalid\n";
        } catch (...) {
            std::cout << "Invalid\n";
        }
    }
}

void Bookstore::handleSu(const std::vector<std::string>& p) {
     if (p.size() < 2 || p.size() > 3) { std::cout << "Invalid\n"; return; }
    if (!isValidId(p[1])) { std::cout << "Invalid\n"; return; }
    if (p.size() == 3 && !isValidPassword(p[2])) {
        std::cout << "Invalid\n"; return;
    }
    auto u = account_.get(p[1]);
    if (!u) { std::cout << "Invalid\n"; return; }

    if (p.size() == 2) {
        if (session_.currentPrivilege() <= u->privilege) {
            std::cout << "Invalid\n"; return;
        }
    } else {
        if (std::string(u->password) != p[2]) {
            std::cout << "Invalid\n"; return;
        }
    }
    session_.push(*u);
}

void Bookstore::handleLogout(const std::vector<std::string>& p) {
    if (p.size() != 1 || !session_.pop()) {
        std::cout << "Invalid\n";
    }
}

void Bookstore::handleRegister(const std::vector<std::string>& p) {
    if (p.size() != 4) { std::cout << "Invalid\n"; return; }
    if (!isValidId(p[1]) || !isValidPassword(p[2]) || !isValidUsername(p[3])) {
        std::cout << "Invalid\n"; return;
    }
    if (account_.exists(p[1])) { std::cout << "Invalid\n"; return; }

    UserRecord u;
    std::strncpy(u.user_id, p[1].c_str(), sizeof(u.user_id) - 1);
    std::strncpy(u.password, p[2].c_str(), sizeof(u.password) - 1);
    std::strncpy(u.username, p[3].c_str(), sizeof(u.username) - 1);
    u.privilege = 1;
    account_.save(u);
    audit_.record(p[1], 1, "register", "self register");
}

void Bookstore::handlePasswd(const std::vector<std::string>& p) {
    if (p.size() < 3 || p.size() > 4) { std::cout << "Invalid\n"; return; }
    if (session_.currentPrivilege() < 1) { std::cout << "Invalid\n"; return; }
    if (!isValidId(p[1])) { std::cout << "Invalid\n"; return; }
    auto u = account_.get(p[1]);
    if (!u) { std::cout << "Invalid\n"; return; }

    if (p.size() == 3) {
        if (session_.currentPrivilege() != 7) { std::cout << "Invalid\n"; return; }
        if (!isValidPassword(p[2])) { std::cout << "Invalid\n"; return; }
        std::strncpy(u->password, p[2].c_str(), sizeof(u->password) - 1);
    } else {
        if (std::string(u->password) != p[2]) { std::cout << "Invalid\n"; return; }
        if (!isValidPassword(p[3])) { std::cout << "Invalid\n"; return; }
        std::strncpy(u->password, p[3].c_str(), sizeof(u->password) - 1);
    }
    account_.save(*u);
    audit_.record(session_.currentUserId(), session_.currentPrivilege(),
                  "passwd", p[1]);
}

void Bookstore::handleUseradd(const std::vector<std::string>& p) {
    if (p.size() != 5) { std::cout << "Invalid\n"; return; }
    if (session_.currentPrivilege() < 3) { std::cout << "Invalid\n"; return; }
    if (!isValidId(p[1]) || !isValidPassword(p[2]) || !isValidUsername(p[4])) {
        std::cout << "Invalid\n"; return;
    }

    if (p[3].size() != 1 || (p[3][0] != '1' && p[3][0] != '3' && p[3][0] != '7')) {
        std::cout << "Invalid\n"; return;
    }
    int priv = p[3][0] - '0';
    if (priv >= session_.currentPrivilege()) { std::cout << "Invalid\n"; return; }
    if (account_.exists(p[1])) { std::cout << "Invalid\n"; return; }

    UserRecord u;
    std::strncpy(u.user_id, p[1].c_str(), sizeof(u.user_id) - 1);
    std::strncpy(u.password, p[2].c_str(), sizeof(u.password) - 1);
    std::strncpy(u.username, p[4].c_str(), sizeof(u.username) - 1);
    u.privilege = priv;
    account_.save(u);
    audit_.record(session_.currentUserId(), session_.currentPrivilege(),
                  "useradd", p[1]);
}

void Bookstore::handleDelete(const std::vector<std::string>& p) {
    if (p.size() != 2) { std::cout << "Invalid\n"; return; }
    if (session_.currentPrivilege() < 7) { std::cout << "Invalid\n"; return; }
    if (!isValidId(p[1])) { std::cout << "Invalid\n"; return; }
    if (!account_.exists(p[1])) { std::cout << "Invalid\n"; return; }
    if (session_.isUserLoggedIn(p[1])) { std::cout << "Invalid\n"; return; }

    account_.remove(p[1]);
    audit_.record(session_.currentUserId(), session_.currentPrivilege(),
                  "delete", p[1]);
}

void Bookstore::handleSelect(const std::vector<std::string>& p) {
    if (p.size() != 2) { std::cout << "Invalid\n"; return; }
    if (session_.currentPrivilege() < 3) { std::cout << "Invalid\n"; return; }
    if (!isValidISBN(p[1])) { std::cout << "Invalid\n"; return; }

    book_.select(p[1]);
    session_.setSelectedIsbn(p[1]);
}

void Bookstore::handleModify(const std::vector<std::string>& p) {
    if (p.size() < 2) { std::cout << "Invalid\n"; return; }
    if (session_.currentPrivilege() < 3) { std::cout << "Invalid\n"; return; }

    std::map<std::string, std::string> params;
    if (!parseParams(std::vector<std::string>(p.begin() + 1, p.end()), params)) {
        std::cout << "Invalid\n"; return;
    }

    for (const auto& kv : params) {
        const std::string& k = kv.first;
        if (k != "-ISBN" && k != "-name" && k != "-author" &&
            k != "-keyword" && k != "-price") {
            std::cout << "Invalid\n"; return;
        }
    }

    std::string oldSel = session_.selectedIsbn();
    std::string sel = oldSel;
    if (!book_.modify(params, sel)) {
        std::cout << "Invalid\n"; return;
    }
    if (sel != oldSel) {
        session_.replaceSelectedIsbn(oldSel, sel);
    }
    audit_.record(session_.currentUserId(), session_.currentPrivilege(), "modify", sel);
}

void Bookstore::handleImport(const std::vector<std::string>& p) {
    if (p.size() != 3) { std::cout << "Invalid\n"; return; }
    if (session_.currentPrivilege() < 3) { std::cout << "Invalid\n"; return; }
    if (!isValidQuantity(p[1]) || !isValidPrice(p[2])) {
        std::cout << "Invalid\n"; return;
    }

    int qty = std::stoi(p[1]);
    double cost = std::stod(p[2]);
    if (qty <= 0 || cost <= 0.0) { std::cout << "Invalid\n"; return; }

    std::string sel = session_.selectedIsbn();
    if (sel.empty()) { std::cout << "Invalid\n"; return; }

    if (!book_.importBook(sel, qty, cost)) {
        std::cout << "Invalid\n"; return;
    }
    finance_.addImport(sel, qty, cost);
    audit_.record(session_.currentUserId(), session_.currentPrivilege(),
                  "import", sel);
}

void Bookstore::handleBuy(const std::vector<std::string>& p) {
    if (p.size() != 3) { std::cout << "Invalid\n"; return; }
    if (session_.currentPrivilege() < 1) { std::cout << "Invalid\n"; return; }
    if (!isValidISBN(p[1]) || !isValidQuantity(p[2])) {
        std::cout << "Invalid\n"; return;
    }

    int qty = std::stoi(p[2]);
    if (qty <= 0) { std::cout << "Invalid\n"; return; }

    auto total = book_.buy(p[1], qty);
    if (!total) { std::cout << "Invalid\n"; return; }

    finance_.addBuy(p[1], qty, *total);
    std::cout << std::fixed << std::setprecision(2) << *total << "\n";
    audit_.record(session_.currentUserId(), session_.currentPrivilege(),
                  "buy", p[1]);
}

void Bookstore::handleShow(const std::vector<std::string>& p) {
    if (p.size() >= 2 && p[1] == "finance") {
        if (session_.currentPrivilege() < 7) { std::cout << "Invalid\n"; return; }
        if (p.size() == 2) {
            finance_.showAllFinance();
        } else if (p.size() == 3) {
            if (!isValidQuantity(p[2])) { std::cout << "Invalid\n"; return; }
            int cnt = std::stoi(p[2]);
            if (!finance_.showFinance(cnt)) std::cout << "Invalid\n";
        } else {
            std::cout << "Invalid\n";
        }
        return;
    }

    if (session_.currentPrivilege() < 1) { std::cout << "Invalid\n"; return; }

    std::map<std::string, std::string> filters;
    if (p.size() > 1) {
        if (!parseParams(std::vector<std::string>(p.begin() + 1, p.end()), filters)) {
            std::cout << "Invalid\n"; return;
        }
    }
    if (filters.size() > 1) { std::cout << "Invalid\n"; return; } // 只允许单条件

        for (const auto& kv : filters) {
        const std::string& k = kv.first;
        const std::string& v = kv.second;

        if (k == "-ISBN") {
            if (!isValidISBN(v)) { std::cout << "Invalid\n"; return; }
        } else if (k == "-name" || k == "-author") {
            if (!isValidText(v)) { std::cout << "Invalid\n"; return; }
        } else if (k == "-keyword") {
            if (!isValidText(v) || v.find('|') != std::string::npos) {
                std::cout << "Invalid\n"; return;
            }
        } else {
            std::cout << "Invalid\n"; return;
        }
    }

    auto books = book_.show(filters);
    if (books.empty()) {
        std::cout << "\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    for (const auto& b : books) {
        std::cout << b.isbn << "\t" << b.name << "\t" << b.author << "\t"
                  << b.keyword << "\t" << b.price << "\t" << b.stock << "\n";
    }
}

void Bookstore::handleReport(const std::vector<std::string>& p) {
    if (session_.currentPrivilege() < 7) { std::cout << "Invalid\n"; return; }
    if (p.size() == 2 && p[1] == "finance") {
        finance_.reportFinance();
    } else if (p.size() == 2 && p[1] == "employee") {
        audit_.reportEmployee();
    } else {
        std::cout << "Invalid\n";
    }
}

void Bookstore::handleLog(const std::vector<std::string>& p) {
    if (p.size() != 1 || session_.currentPrivilege() < 7) {
        std::cout << "Invalid\n";
        return;
    }
    audit_.logAll();
}