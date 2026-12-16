#include "bank.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <utility>

Account::Account(int id, double balance, int client_id)
    : id_(id), balance_(balance), client_id_(client_id) {
    if (id <= 0 || client_id <= 0 || !std::isfinite(balance)) {
        throw std::invalid_argument("Некорректные данные счёта");
    }
}

int Account::get_id() const { return id_; }
double Account::get_balance() const { return balance_; }
int Account::get_client_id() const { return client_id_; }

void Account::set_balance(double balance) {
    if (!std::isfinite(balance)) {
        throw std::invalid_argument("Баланс должен быть конечным числом");
    }
    balance_ = balance;
}

void Account::print_info(std::ostream& out) const {
    out << get_type() << " ID: " << id_ << " Клиент: " << client_id_
        << " Баланс: " << balance_ << " Проценты за год: " << annual_interest() << '\n';
}

// Учебные ставки: накопительный — 5% дохода, кредитный — 20% от долга.
std::string CurrentAccount::get_type() const { return "Current"; }
double CurrentAccount::annual_interest() const { return 0; }
std::string SavingsAccount::get_type() const { return "Savings"; }
double SavingsAccount::annual_interest() const { return std::max(0.0, get_balance()) * 0.05; }
std::string CreditAccount::get_type() const { return "Credit"; }
double CreditAccount::annual_interest() const { return std::max(0.0, -get_balance()) * 0.20; }

SearchByType::SearchByType(std::string type) : type_(std::move(type)) {}
bool SearchByType::matches(const Account& account) const {
    return account.get_type() == type_;
}

SearchByMinBalance::SearchByMinBalance(double min_balance) : min_balance_(min_balance) {}
bool SearchByMinBalance::matches(const Account& account) const {
    return account.get_balance() >= min_balance_;
}

void BankCommands::add_client(int id, const std::string& name) {
    if (id <= 0 || name.empty()) { throw std::invalid_argument("Некорректный ID или пустое имя"); }
    if (!data_.clients_.emplace(id, Client{id, name}).second) {
        throw std::invalid_argument("Запись с таким ID уже есть");
    }
}

void BankCommands::update_client(int id, const std::string& name) {
    auto it = data_.clients_.find(id);
    if (it == data_.clients_.end() || name.empty()) { throw std::invalid_argument("Клиент не найден или имя пустое"); }
    it->second.name = name;
}

void BankCommands::delete_client(int id) {
    const bool has_accounts = std::any_of(data_.accounts_.begin(), data_.accounts_.end(),
        [id](const auto& entry) { return entry.second->get_client_id() == id; });
    if (has_accounts) throw std::invalid_argument("У клиента есть счета");
    if (!data_.clients_.erase(id)) throw std::invalid_argument("Клиент не найден");
}

void BankCommands::add_account(std::unique_ptr<Account> account) {
    if (!account || !data_.clients_.contains(account->get_client_id())) throw std::invalid_argument("Проверьте счёт и ID клиента");
    const int id = account->get_id();
    if (!data_.accounts_.emplace(id, std::move(account)).second) {
        throw std::invalid_argument("Запись с таким ID уже есть");
    }
}

void BankCommands::update_balance(int id, double balance) {
    auto it = data_.accounts_.find(id);
    if (it == data_.accounts_.end() || !std::isfinite(balance)) throw std::invalid_argument("Счёт не найден или баланс некорректен");
    it->second->set_balance(balance);
}

void BankCommands::delete_account(int id) {
    if (!data_.accounts_.erase(id)) throw std::invalid_argument("Счёт не найден");
    std::erase_if(data_.transactions_, [id](const auto& entry) {
        return entry.second.account_id == id;
    });
}

void BankCommands::add_transaction(const Transaction& transaction) {
    if (transaction.id <= 0 || !data_.accounts_.contains(transaction.account_id)
        || !std::isfinite(transaction.amount) || transaction.date.empty()) { throw std::invalid_argument("Проверьте данные транзакции и ID счёта"); }
    if (!data_.transactions_.emplace(transaction.id, transaction).second) {
        throw std::invalid_argument("Запись с таким ID уже есть");
    }
}

void BankCommands::update_transaction(const Transaction& transaction) {
    auto it = data_.transactions_.find(transaction.id);
    if (it == data_.transactions_.end() || !data_.accounts_.contains(transaction.account_id)
        || !std::isfinite(transaction.amount) || transaction.date.empty()) { throw std::invalid_argument("Проверьте ID и данные транзакции"); }
    it->second = transaction;
}

void BankCommands::delete_transaction(int id) {
    if (!data_.transactions_.erase(id)) throw std::invalid_argument("Транзакция не найдена");
}

void BankCommands::delete_accounts(const SearchCriteria& criteria) {
    const auto selected = BankQueries(data_).find_accounts(criteria);
    for (const Account* account : selected) {
        delete_account(account->get_id());
    }
}

const Client* BankQueries::find_client(int id) const {
    const auto it = data_.clients_.find(id);
    return it == data_.clients_.end() ? nullptr : &it->second;
}

const Account* BankQueries::find_account(int id) const {
    auto it = data_.accounts_.find(id);
    return it == data_.accounts_.end() ? nullptr : it->second.get();
}

const Transaction* BankQueries::find_transaction(int id) const {
    const auto it = data_.transactions_.find(id);
    return it == data_.transactions_.end() ? nullptr : &it->second;
}


std::vector<const Account*> BankQueries::find_accounts(const SearchCriteria& criteria) const {
    auto result = all_accounts();
    std::erase_if(result, [&criteria](const Account* account) { return !criteria.matches(*account); });
    return result;
}

std::vector<const Account*> BankQueries::all_accounts() const {
    std::vector<const Account*> result;
    std::transform(data_.accounts_.begin(), data_.accounts_.end(), std::back_inserter(result),
        [](const auto& entry) { return entry.second.get(); });
    return result;
}

std::size_t BankQueries::count_accounts(const SearchCriteria& criteria) const {
    return static_cast<std::size_t>(std::count_if(data_.accounts_.begin(), data_.accounts_.end(),
        [&criteria](const auto& entry) { return criteria.matches(*entry.second); }));
}

double BankQueries::get_total_balance() const {
    return std::accumulate(data_.accounts_.begin(), data_.accounts_.end(), 0.0,
        [](double sum, const auto& entry) { return sum + entry.second->get_balance(); });
}

std::vector<const Account*> BankQueries::top_accounts(std::size_t count) const {
    auto result = all_accounts();
    std::sort(result.begin(), result.end(), [](const Account* first, const Account* second) {
        if (first->get_balance() == second->get_balance()) { return first->get_id() < second->get_id(); }
        return first->get_balance() > second->get_balance();
    });
    result.resize(std::min(count, result.size()));
    return result;
}

