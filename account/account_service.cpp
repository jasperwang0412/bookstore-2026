#include "account/account_service.hpp"
#include "common/constants.hpp"
#include <cstring>

void AccountService::init() {
    index_.load(cfg::ACCOUNT_INDEX);

    if (!exists("root")) {
        UserRecord root;
        std::strncpy(root.user_id, "root", sizeof(root.user_id) - 1);
        std::strncpy(root.password, "sjtu", sizeof(root.password) - 1);
        std::strncpy(root.username, "root", sizeof(root.username) - 1);
        root.privilege = 7;
        save(root);
    }
}

bool AccountService::exists(const std::string& id) const {
    return index_.find(id).has_value();
}

std::optional<UserRecord> AccountService::get(const std::string& id) {
    auto idx = index_.find(id);
    if (!idx) return std::nullopt;

    UserRecord u;
    if (!data_.readAt(*idx, &u)) {
        return std::nullopt;
    }
    return u;
}

void AccountService::save(const UserRecord& u) {
    long idx = data_.append(&u);
    index_.insert(std::string(u.user_id), idx);
    saveIndex();
}

void AccountService::remove(const std::string& id) {
    index_.erase(id);
    saveIndex();
}

void AccountService::saveIndex() {
    index_.save(cfg::ACCOUNT_INDEX);
}