#pragma once

#include <cstddef>
#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct Client {
    int id;
    std::string name;
};

struct Transaction {
    int id;
    int account_id;
    double amount;
    std::string date;
};

class Account {
public:
    Account(int id, double balance, int client_id);
    virtual ~Account() = default;
    int get_id() const;
    double get_balance() const;
    int get_client_id() const;
    virtual std::string get_type() const = 0;
    virtual double annual_interest() const = 0;
    void set_balance(double balance);
    void print_info(std::ostream& out) const;

private:
    int id_;
    double balance_;
    int client_id_;
};

class CurrentAccount : public Account {
public:
    using Account::Account;
    std::string get_type() const override;
    double annual_interest() const override;
};

class SavingsAccount : public Account {
public:
    using Account::Account;
    std::string get_type() const override;
    double annual_interest() const override;
};

class CreditAccount : public Account {
public:
    using Account::Account;
    std::string get_type() const override;
    double annual_interest() const override;
};

class SearchCriteria {
public:
    virtual ~SearchCriteria() = default;
    virtual bool matches(const Account& account) const = 0;
};

class SearchByType : public SearchCriteria {
public:
    explicit SearchByType(std::string type);
    bool matches(const Account& account) const override;
private:
    std::string type_;
};

class SearchByMinBalance : public SearchCriteria {
public:
    explicit SearchByMinBalance(double min_balance);
    bool matches(const Account& account) const override;
private:
    double min_balance_;
};

// Shared in-memory state. Commands write it; queries only observe it.
class BankData {
    friend class BankCommands;
    friend class BankQueries;
    std::map<int, Client> clients_;
    std::vector<std::unique_ptr<Account>> accounts_;
    std::map<int, Transaction> transactions_;
};

class BankCommands {
public:
    explicit BankCommands(BankData& data) : data_(data) {}
    // Commands change data; BankQueries exposes read-only operations.
    bool add_client(int id, const std::string& name);
    bool update_client(int id, const std::string& name);
    bool delete_client(int id);
    bool add_account(std::unique_ptr<Account> account);
    bool update_balance(int id, double balance);
    bool delete_account(int id);
    // Транзакции — записи журнала; CRUD журнала не пересчитывает баланс.
    bool add_transaction(const Transaction& transaction);
    bool update_transaction(const Transaction& transaction);
    bool delete_transaction(int id);
    std::size_t delete_accounts(const SearchCriteria& criteria);

private:
    BankData& data_; // State must outlive the service.
};

class BankQueries {
public:
    explicit BankQueries(const BankData& data) : data_(data) {}
    const Client* find_client(int id) const;
    const Account* find_account(int id) const;
    const Transaction* find_transaction(int id) const;
    const std::map<int, Client>& clients() const;
    const std::map<int, Transaction>& transactions() const;
    std::vector<const Account*> find_accounts(const SearchCriteria& criteria) const;
    std::vector<const Account*> all_accounts() const;
    std::size_t count_accounts(const SearchCriteria& criteria) const;
    double get_total_balance() const;
    std::vector<const Account*> top_accounts(std::size_t count) const;

private:
    const BankData& data_;
};
