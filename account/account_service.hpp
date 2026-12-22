#pragma once
#include <string>
#include <optional>
#include "common/types.hpp"
#include "storage/flat_file.hpp"
#include "storage/block_list.hpp"

class AccountService {
    BlockList<std::string, long> index_;
    FlatFile data_;

public:
    AccountService() : data_("account.dat", sizeof(UserRecord)) {}

    // 启动时调用：加载索引，首次运行时创建 root
    void init();

    bool exists(const std::string& id) const;
    std::optional<UserRecord> get(const std::string& id) const;

    // 新增或覆盖保存（实际采用追加新记录 + 更新索引偏移）
    void save(const UserRecord& u);

    void remove(const std::string& id);

    // 持久化索引到磁盘
    void saveIndex();
};