#pragma once
#include <fstream>
#include <string>
#include "common/constants.hpp"
#include "common/types.hpp"
#include "storage/flat_file.hpp"

struct AuditMeta {
    long long count;
    AuditMeta() : count(0) {}
};

class AuditLogger {
    FlatFile data_;
    std::fstream metaFile_;
    AuditMeta meta_;

    void writeMeta();
    void readMeta();

public:
    AuditLogger();

    // 记录一条操作日志
    void record(const std::string& operatorId, int privilege,
                const std::string& action, const std::string& detail);

    // log 指令：输出全部系统日志
    void logAll() const;

    // report employee 指令：输出员工工作报告
    void reportEmployee() const;
};