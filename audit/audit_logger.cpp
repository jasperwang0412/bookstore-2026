#include "audit/audit_logger.hpp"
#include <iostream>
#include <cstring>

AuditLogger::AuditLogger()
    : data_(cfg::AUDIT_FILE, sizeof(AuditRecord)) {
    metaFile_.open(cfg::AUDIT_META,
                   std::ios::in | std::ios::out | std::ios::binary);
    if (!metaFile_.is_open()) {
        std::ofstream out(cfg::AUDIT_META, std::ios::binary);
        out.close();
        metaFile_.open(cfg::AUDIT_META,
                       std::ios::in | std::ios::out | std::ios::binary);
    }

    metaFile_.seekg(0, std::ios::end);
    long sz = (long)metaFile_.tellg();
    if (sz >= (long)sizeof(AuditMeta)) {
        readMeta();
    } else {
        meta_ = AuditMeta();
        writeMeta();
    }

    long actual = data_.count();
    if (actual != meta_.count) {
        meta_.count = actual;
        writeMeta();
    }
}

void AuditLogger::writeMeta() {
    metaFile_.clear();
    metaFile_.seekp(0, std::ios::beg);
    metaFile_.write(reinterpret_cast<const char*>(&meta_), sizeof(AuditMeta));
    metaFile_.flush();
}

void AuditLogger::readMeta() {
    metaFile_.clear();
    metaFile_.seekg(0, std::ios::beg);
    metaFile_.read(reinterpret_cast<char*>(&meta_), sizeof(AuditMeta));
    metaFile_.clear();
}

void AuditLogger::record(const std::string& operatorId, int privilege,
                         const std::string& action, const std::string& detail) {
    AuditRecord rec;
    rec.log_id = meta_.count + 1;
    std::strncpy(rec.operator_id, operatorId.c_str(),
                 sizeof(rec.operator_id) - 1);
    rec.privilege = privilege;
    std::strncpy(rec.action, action.c_str(), sizeof(rec.action) - 1);
    std::strncpy(rec.detail, detail.c_str(), sizeof(rec.detail) - 1);

    data_.append(&rec);
    ++meta_.count;
    writeMeta();
}

void AuditLogger::logAll() const {
    std::cout << "===== SYSTEM LOG =====\n";
    std::ifstream in(cfg::AUDIT_FILE, std::ios::binary);
    if (!in) {
        std::cout << "(empty)\n";
        return;
    }
    AuditRecord rec;
    while (in.read(reinterpret_cast<char*>(&rec), sizeof(AuditRecord))) {
        std::cout << rec.log_id << "\t"
                  << rec.operator_id << "(" << rec.privilege << ")\t"
                  << rec.action << "\t"
                  << rec.detail << "\n";
    }
    std::cout << "======================\n";
}

void AuditLogger::reportEmployee() const {
    std::cout << "===== EMPLOYEE REPORT =====\n";
    std::ifstream in(cfg::AUDIT_FILE, std::ios::binary);
    if (!in) {
        std::cout << "(empty)\n";
        return;
    }
    AuditRecord rec;
    while (in.read(reinterpret_cast<char*>(&rec), sizeof(AuditRecord))) {
        if (rec.privilege >= 3) {
            std::cout << rec.operator_id << " : "
                      << rec.action << " " << rec.detail << "\n";
        }
    }
    std::cout << "===========================\n";
}