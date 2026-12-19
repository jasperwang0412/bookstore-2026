# 书店管理系统（Bookstore Management System）总体设计文档

## 1. 项目名称 / 文档作者

- **项目名称**：书店管理系统（Bookstore Management System）
- **文档作者**：`王子珩`
- **开发语言**：C++17

---

## 2. 程序功能概述

本系统是一个基于命令行交互的书店管理系统，支持四类角色权限（数字越大权限越高）：

- **游客（0）**：注册账户、登录账户；
- **顾客（1）**：检索图书、购买图书、修改密码、登出；
- **员工（3）**：包含顾客功能，可创建顾客账户、选中图书、录入/修改图书信息、进货补充库存；
- **店长（7）**：包含员工功能，可创建员工账户、删除账户、查询财务收支、查看员工报告与系统日志。

核心特性：
1. **嵌套登录**：支持多账户同时登录及同账户重复登录，指令由栈顶最后登录账户执行，登出后自动恢复上一层选中态。
2. **外存持久化**：主体数据均存放在 9 个二进制文件中，实时读写外存；多次启停程序状态连续。
3. **块状链表索引**：图书与账户索引采用块状链表实现，支持 \(10^5\) 量级数据。
4. **文件数限制**：运行期间固定生成 9 个数据文件，满足不超过 20 个文件的要求。

---

## 3. 主体逻辑说明

1. **启动初始化**：检查外存文件；首次运行时自动创建店主账户（`root`，密码 `sjtu`，权限 `7`）；加载块状链表索引并恢复财务、日志元数据。
2. **主循环**：按行读取标准输入直至 EOF 或 `quit`/`exit`；空行静默跳过；采用引号感知分词 `tokenize()`，引号未闭合或格式错误输出 `Invalid\n`。
3. **指令分发与校验**：由 `Bookstore::run()` 解析指令并分发至对应 handler；依次校验参数个数、当前栈顶权限、字段字符集/长度/值域，校验失败统一输出 `Invalid\n` 且不写入外存。
4. **业务执行与落盘**：调用 `AccountService` / `BookService` / `FinanceManager` / `AuditLogger` 完成业务；定长记录通过 `FlatFile` 读写，索引通过 `BlockList` 维护并即时落盘。
5. **退出**：`quit`、`exit` 或 EOF 正常退出，析构时刷盘并关闭文件句柄。

---

## 4. 代码文件结构，即 `main` 函数与各个类的关系

### 4.1 代码文件结构

```text
Bookstore/
├── Makefile
├── .gitignore
├── README.md
├── docs/
│   ├── requirements.md
│   └── design.md
├── main.cpp
├── common/
│   ├── constants.hpp
│   ├── types.hpp
│   └── utils.hpp
├── storage/
│   ├── flat_file.hpp
│   └── block_list.hpp
├── session/
│   └── session_manager.hpp
├── account/
│   ├── account_service.hpp
│   └── account_service.cpp
├── book/
│   ├── book_service.hpp
│   └── book_service.cpp
├── finance/
│   ├── finance_manager.hpp
│   └── finance_manager.cpp
├── audit/
│   ├── audit_logger.hpp
│   └── audit_logger.cpp
├── bookstore.hpp
└── bookstore.cpp
```

### 4.2 `main` 函数与各类的关系

`main.cpp` 仅负责启动 `Bookstore`：

```cpp
int main() {
    Bookstore app;
    app.run();
    return 0;
}
```

类关系如下（`+` 表示 public，`-` 表示 private）：

![alt text](image.png)

---

## 5. 功能设计

### 5.1 各模块的功能和对外接口

| 模块 | 类 / 文件 | 功能概述 | 对外接口 |
| :--- | :--- | :--- | :--- |
| 主控模块 | `Bookstore` (`bookstore.hpp/cpp`) | 解析命令行、分发全部指令、统一错误处理 | `run()`；`handleSu/Logout/Register/Passwd/Useradd/Delete/Select/Modify/Import/Buy/Show/Report/Log` |
| 会话模块 | `SessionManager` (`session_manager.hpp`) | 管理嵌套登录栈、当前用户权限、每层选中图书、在线检查 | `currentPrivilege`, `currentUserId`, `selectedIsbn`, `setSelectedIsbn`, `push`, `pop`, `isUserLoggedIn` |
| 账户模块 | `AccountService` (`account_service.hpp/cpp`) | `root` 初始化、账户增删改查及索引持久化 | `init`, `exists`, `get`, `save`, `remove`, `saveIndex` |
| 图书模块 | `BookService` (`book_service.hpp/cpp`) | 图书检索、`select`/`modify`/`import`/`buy`、关键词分段索引维护 | `init`, `get`, `save`, `select`, `modify`, `import`, `buy`, `show`, `saveIndex` |
| 财务模块 | `FinanceManager` (`finance_manager.hpp/cpp`) | 记录收支流水、统计总额、财务查询与报表 | `addImport`, `addBuy`, `showFinance`, `showAllFinance`, `reportFinance` |
| 审计模块 | `AuditLogger` (`audit_logger.hpp/cpp`) | 记录员工与系统操作日志、输出日志与员工报告 | `record`, `logAll`, `reportEmployee` |
| 存储模块 | `FlatFile` / `BlockList` (`storage/`) | 定长记录读写、块状链表索引增删查与持久化 | `FlatFile`: `count/append/readAt`；`BlockList`: `insert/erase/find/traverse/save/load` |

### 5.2 功能结构图

```text
书店管理系统
├── 命令行交互（Bookstore）
│   ├── 行输入清理与引号感知分词（trim / tokenize / parseParams）
│   ├── 17 条指令路由与权限校验
│   └── 统一 Invalid 输出
├── 会话管理（SessionManager）
│   ├── 嵌套登录栈 push / pop
│   ├── 当前权限与当前用户查询
│   └── 每层独立 selected_isbn
├── 账户服务（AccountService）
│   ├── root 初始化
│   ├── register / su / passwd / useradd / delete
│   └── account.idx 块状链表维护
├── 图书服务（BookService）
│   ├── select 选书 / 建空书
│   ├── modify 修改属性 / ISBN 迁移 / 关键词查重
│   ├── import 进货增库 / buy 购书扣库
│   ├── show 按 ISBN/书名/作者/关键词检索
│   └── index_keyword.idx 分段索引维护
├── 财务服务（FinanceManager）
│   ├── finance.dat 流水追加
│   ├── finance_meta.dat 收支累计
│   └── show finance / report finance
├── 审计服务（AuditLogger）
│   ├── audit_log.dat 操作日志追加
│   ├── log_meta.dat 日志计数
│   └── log / report employee
└── 存储引擎（storage/）
    ├── FlatFile 定长记录文件
    └── BlockList<K,V> 块状链表索引
```

---

## 6. 数据库设计

### 6.1 需要存储的数据

1. **账户数据**：`UserID`、`Password`、`Username`、`Privilege`；
2. **图书数据**：`ISBN`、`BookName`、`Author`、`Keyword`、`Price`、`Stock`；
3. **财务流水**：交易序号、类型（收入/支出）、`ISBN`、数量、交易金额；
4. **审计日志**：日志序号、操作者 `UserID`、权限、操作指令名、操作明细；
5. **索引数据**：账户 `UserID → 偏移`、图书 `ISBN → 偏移`、关键词段 `Keyword\tISBN` 有序索引；
6. **汇总元数据**：交易总笔数、累计收入、累计支出、日志序号计数器。

### 6.2 存储方式（共 9 个文件）

| 序号 | 文件名 | 存储方式 | 存储内容 | 写入时机 |
| :---: | :--- | :--- | :--- | :--- |
| 1 | `account.dat` | 定长记录文件 | `UserRecord` | root 初始化、注册、开户、改密 |
| 2 | `account.idx` | 块状链表索引 | `UserID → 记录偏移` | 账户增删改后即时保存 |
| 3 | `book_isbn.dat` | 定长记录文件 | `BookRecord` | `select`、`modify`、`import`、`buy` |
| 4 | `book_isbn.idx` | 块状链表索引 | `ISBN → 记录偏移` | 图书增改后即时保存 |
| 5 | `index_keyword.idx` | 块状链表索引 | `关键词段 + '\t' + ISBN` | `modify -keyword` 同步更新 |
| 6 | `finance.dat` | 定长追加文件 | `FinanceRecord` | 每次 `import` / `buy` |
| 7 | `finance_meta.dat` | 定长单记录 | `{count, totalIncome, totalExpense}` | 每次交易后更新 |
| 8 | `audit_log.dat` | 定长追加文件 | `AuditRecord` | 关键操作后追加 |
| 9 | `log_meta.dat` | 定长单记录 | `{log_id_counter}` | 每次写审计日志后更新 |

存储细节：
- **块状链表**：块容量 `BLOCK_CAPACITY = 200`；块内含 `prev/next/cnt` 与有序键值数组；满块分裂、空块回收至 `free_ids_`；索引按块持久化，启动时恢复。
- **主体数据不驻留内存**：`UserRecord` / `BookRecord` 每次通过 `FlatFile::readAt` 从磁盘按偏移读取。
- **关键词索引**：`keyword` 按 `|` 拆段，每段独立插入索引，避免子串误匹配；`show -name` / `-author` 为子串匹配，遍历主索引读取后过滤。
- **金额输入格式**：合法金额为整数或带 1~2 位小数的十进制数，整数部分至少 1 位，最大长度 13，即 `^[0-9]+(\.[0-9]{1,2})?$`；拒绝 `1.234`、`.12`、`1.`、`.`、`1..2`；输出固定两位小数。

---

## 7. 类、结构体设计






### 7.1 结构体（`common/types.hpp`）

```cpp
struct UserRecord {
    char user_id[32];
    char password[32];
    char username[32];
    int  privilege;          // 1 / 3 / 7
};

struct BookRecord {
    char   isbn[24];
    char   name[64];
    char   author[64];
    char   keyword[64];      // '|' 分隔关键词段
    double price;
    int    stock;
};

struct FinanceRecord {
    int64_t txid;
    int32_t type;            // 1 = import 支出，2 = buy 收入
    char    isbn[24];
    int32_t quantity;
    double  amount;
};

struct AuditRecord {
    int64_t log_id;
    char    operator_id[32];
    int32_t privilege;
    char    action[32];
    char    detail[96];
};
```

### 7.2 核心类设计

```cpp
struct SessionContext {          //表示登录栈中的一层会话，记录这一层“是谁登录、权限多少、当前选中哪本书”。
    char user_id[32];
    int  privilege;
    char selected_isbn[24];
};

class SessionManager {           //管理嵌套登录栈，提供当前操作上下文查询和选中图书状态维护。
    std::vector<SessionContext> stack_;
public:
    int    currentPrivilege() const;
    std::string currentUserId() const;
    std::string selectedIsbn() const;
    void   setSelectedIsbn(const std::string& isbn);
    void   push(const UserRecord& u);
    bool   pop();
    bool   isUserLoggedIn(const std::string& id) const;
};

class FlatFile {                 //统一封装所有 .dat 二进制文件的定长记录读写。
    std::fstream file_;
    size_t rec_size_;
public:
    FlatFile(const std::string& path, size_t rec_size);
    long count();
    long append(const void* data);
    bool readAt(long idx, void* data);
};

template <typename K, typename V> 
class BlockList {                //实现外存动态有序索引，即“主键 → 位置/值”的映射。
    struct Block {
        K keys[200];
        V vals[200];
        int cnt = 0;
        int prev = -1, next = -1;
    };
    std::vector<Block> blocks_;
    int head_ = -1;
    std::vector<int> freeIds_;
public:
    void insert(const K& key, const V& val);
    void erase(const K& key);
    std::optional<V> find(const K& key) const;
    void traverse(const std::function<void(const K&, const V&)>& fn) const;
    void save(const std::string& path) const;
    void load(const std::string& path);
};

class AccountService {           //管理账户主数据与账户索引，完成首次初始化、查重、读写、删除。
    BlockList<std::string, long> index_;
    FlatFile data_;
public:
    void init();
    bool exists(const std::string& id) const;
    std::optional<UserRecord> get(const std::string& id) const;  //通过索引拿记录下标，再从 account.dat 读出完整 UserRecord。
    void save(const UserRecord& u);
    void remove(const std::string& id);
    void saveIndex();       //把账户索引落盘到 account.idx。
};

class BookService {            //管理图书主数据、ISBN 主索引和关键词倒排索引，完成选中、修改、进货、购买、检索。
    BlockList<std::string, long> index_;
    BlockList<std::string, std::string> kwIndex_;
    FlatFile data_;
public:
    void init();
    std::optional<BookRecord> get(const std::string& isbn) const;
    void save(const BookRecord& b);
    void select(const std::string& isbn);
    bool modify(const std::map<std::string, std::string>& params, const std::string& selectedIsbn); 
    //校验并修改书名/作者/关键词/价格/ISBN；处理 ISBN 迁移、关键词索引删旧插新、重复关键词检查。
    bool import(int quantity, double totalCost);
    std::optional<double> buy(const std::string& isbn, int quantity);
    std::vector<BookRecord> show(const std::map<std::string, std::string>& filters) const;
    void saveIndex();
};

class FinanceManager {          //记录每笔收支流水，维护财务汇总元数据，支持财务查询和报表。
    FlatFile data_;
    FlatFile meta_;
    long count_ = 0;
    double totalIncome_ = 0.0;
    double totalExpense_ = 0.0;
public:
    FinanceManager();
    void addImport(const std::string& isbn, int qty, double cost); //追加 type=1 支出流水，增加 totalExpense_ 和 count_，更新 meta。
    void addBuy(const std::string& isbn, int qty, double income); //追加 type=2 收入流水，增加 totalIncome_ 和 count_，更新 meta。
    void showFinance(int n) const;
    void showAllFinance() const;
    void reportFinance() const;
};

class AuditLogger {              //记录系统关键操作和员工行为，支撑 log 和 report employee。
    FlatFile data_;
    FlatFile meta_;
    long count_ = 0;
public:
    AuditLogger();
    void record(const std::string& operatorId, int privilege,
                const std::string& action, const std::string& detail);
    void logAll() const;
    void reportEmployee() const;
};
```

---
