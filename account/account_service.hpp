#pragma once
#include <string>
#include <optional>
#include "common/constants.hpp"
#include "common/types.hpp"
#include "storage/flat_file.hpp"
#include "storage/block_list.hpp"

class AccountService {
    BlockList<std::string, long> index_;
    FlatFile data_;

public:
    AccountService() : data_(cfg::ACCOUNT_FILE, sizeof(UserRecord)) {}

    void init();

    bool exists(const std::string& id) const;
    std::optional<UserRecord> get(const std::string& id);

    void save(const UserRecord& u);
    void remove(const std::string& id);
    void saveIndex();
};