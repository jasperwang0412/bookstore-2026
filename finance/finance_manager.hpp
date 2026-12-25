#pragma once
#include <fstream>
#include <string>
#include "common/constants.hpp"
#include "common/types.hpp"
#include "storage/flat_file.hpp"

struct FinanceMeta {
    long long count;
    double totalIncome;
    double totalExpense;

    FinanceMeta() : count(0), totalIncome(0.0), totalExpense(0.0) {}
};

class FinanceManager {
    FlatFile data_;               // finance.dat：追加 FinanceRecord
    std::fstream metaFile_;       // finance_meta.dat：覆盖读写汇总
    FinanceMeta  meta_;

    void writeMeta();
    void readMeta();

public:
    FinanceManager();

    void addImport(const std::string& isbn, int qty, double cost);
    void addBuy(const std::string& isbn, int qty, double income);

    // n < 0 表示无参数，输出全部累计；n == 0 输出空行；n > count 返回 false
    bool showFinance(int n) const;
    void showAllFinance() const;

    // report finance：按顺序输出全部流水（不参与自动测试，手动展示）
    void reportFinance() const;
};