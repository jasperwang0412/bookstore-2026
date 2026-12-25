#include "finance/finance_manager.hpp"
#include <iostream>
#include <iomanip>
#include <cstring>

FinanceManager::FinanceManager()
    : data_(cfg::FINANCE_FILE, sizeof(FinanceRecord)) {
    metaFile_.open(cfg::FINANCE_META,
                   std::ios::in | std::ios::out | std::ios::binary);
    if (!metaFile_.is_open()) {
        std::ofstream out(cfg::FINANCE_META, std::ios::binary);
        out.close();
        metaFile_.open(cfg::FINANCE_META,
                       std::ios::in | std::ios::out | std::ios::binary);
    }

    metaFile_.seekg(0, std::ios::end);
    long sz = (long)metaFile_.tellg();
    if (sz >= (long)sizeof(FinanceMeta)) {
        readMeta();
    } else {
        meta_ = FinanceMeta();
        writeMeta();
    }

    // 以 finance.dat 实际条数兜底校准，防止 meta 丢失或不同步
    long actualCount = data_.count();
    if (actualCount != meta_.count) {
        meta_.count = actualCount;
        meta_.totalIncome = 0.0;
        meta_.totalExpense = 0.0;
        for (long i = 0; i < actualCount; ++i) {
            FinanceRecord rec;
            if (!data_.readAt(i, &rec)) break;
            if (rec.type == 1) meta_.totalExpense += rec.amount;
            else if (rec.type == 2) meta_.totalIncome += rec.amount;
        }
        writeMeta();
    }
}

void FinanceManager::writeMeta() {
    metaFile_.clear();
    metaFile_.seekp(0, std::ios::beg);
    metaFile_.write(reinterpret_cast<const char*>(&meta_),
                    sizeof(FinanceMeta));
    metaFile_.flush();
}

void FinanceManager::readMeta() {
    metaFile_.clear();
    metaFile_.seekg(0, std::ios::beg);
    metaFile_.read(reinterpret_cast<char*>(&meta_),
                   sizeof(FinanceMeta));
    metaFile_.clear();
}

void FinanceManager::addImport(const std::string& isbn, int qty, double cost) {
    FinanceRecord rec;
    rec.txid = meta_.count + 1;
    rec.type = 1;
    std::strncpy(rec.isbn, isbn.c_str(), sizeof(rec.isbn) - 1);
    rec.quantity = qty;
    rec.amount = cost;

    data_.append(&rec);
    ++meta_.count;
    meta_.totalExpense += cost;
    writeMeta();
}

void FinanceManager::addBuy(const std::string& isbn, int qty, double income) {
    FinanceRecord rec;
    rec.txid = meta_.count + 1;
    rec.type = 2;
    std::strncpy(rec.isbn, isbn.c_str(), sizeof(rec.isbn) - 1);
    rec.quantity = qty;
    rec.amount = income;

    data_.append(&rec);
    ++meta_.count;
    meta_.totalIncome += income;
    writeMeta();
}

bool FinanceManager::showFinance(int n) const {
    if (n == 0) {
        std::cout << "\n";
        return true;
    }

    long long total = meta_.count;
    if (n < 0) {
        std::cout << std::fixed << std::setprecision(2)
                  << "+ " << meta_.totalIncome
                  << " - " << meta_.totalExpense << "\n";
        return true;
    }

    if (n > total) return false;

    double inc = 0.0;
    double exp = 0.0;

    const_cast<FlatFile&>(data_); // 仅为清晰，下面直接用另一个读取方式
    std::ifstream in(cfg::FINANCE_FILE, std::ios::binary);
    if (!in) return false;

    long long start = total - n;
    in.seekg((std::streamoff)(start * (long long)sizeof(FinanceRecord)));
    for (long long i = 0; i < n; ++i) {
        FinanceRecord rec;
        in.read(reinterpret_cast<char*>(&rec), sizeof(FinanceRecord));
        if (!in) break;
        if (rec.type == 1) exp += rec.amount;
        else if (rec.type == 2) inc += rec.amount;
    }

    std::cout << std::fixed << std::setprecision(2)
              << "+ " << inc << " - " << exp << "\n";
    return true;
}

void FinanceManager::showAllFinance() const {
    std::cout << std::fixed << std::setprecision(2)
              << "+ " << meta_.totalIncome
              << " - " << meta_.totalExpense << "\n";
}

void FinanceManager::reportFinance() const {
    std::cout << "===== FINANCE REPORT =====\n";
    std::cout << std::fixed << std::setprecision(2);
    std::ifstream in(cfg::FINANCE_FILE, std::ios::binary);
    if (!in) {
        std::cout << "(empty)\n";
        return;
    }

    FinanceRecord rec;
    while (in.read(reinterpret_cast<char*>(&rec), sizeof(FinanceRecord))) {
        std::cout << rec.txid << "\t"
                  << (rec.type == 1 ? "IMPORT" : "BUY") << "\t"
                  << rec.isbn << "\t"
                  << rec.quantity << "\t"
                  << rec.amount << "\n";
    }
    std::cout << "==========================\n";
}