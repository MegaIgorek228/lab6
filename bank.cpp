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

bool BankCommands::add_client(int id, const std::string& name) {
    if (id <= 0 || name.empty()) { return false; }
    return data_.clients_.emplace(id, Client{id, name}).second;
}

bool BankCommands::update_client(int id, const std::string& name) {
    auto it = data_.clients_.find(id);
    if (it == data_.clients_.end() || name.empty()) { return false; }
    it->second.name = name;
    return true;
}

bool BankCommands::delete_client(int id) {
    const bool has_accounts = std::any_of(data_.accounts_.begin(), data_.accounts_.end(),
        [id](const std::unique_ptr<Account>& account) { return account->get_client_id() == id; });
    return !has_accounts && data_.clients_.erase(id) != 0;
}

bool BankCommands::add_account(std::unique_ptr<Account> account) {
    if (!account || !BankQueries(data_).find_client(account->get_client_id()) || BankQueries(data_).find_account(account->get_id())) {
        return false;
    }
    data_.accounts_.push_back(std::move(account));
    return true;
}

bool BankCommands::update_balance(int id, double balance) {
    if (!std::isfinite(balance)) { return false; }
    const auto it = std::find_if(data_.accounts_.begin(), data_.accounts_.end(),
        [id](const std::unique_ptr<Account>& account) { return account->get_id() == id; });
    if (it == data_.accounts_.end()) { return false; }
    (*it)->set_balance(balance);
    return true;
}

bool BankCommands::delete_account(int id) {
    const auto it = std::find_if(data_.accounts_.begin(), data_.accounts_.end(),
        [id](const std::unique_ptr<Account>& account) { return account->get_id() == id; });
    if (it == data_.accounts_.end()) { return false; }
    // Удаляем связанные записи, чтобы не оставить транзакции без счёта.
    std::erase_if(data_.transactions_, [id](const auto& entry) { return entry.second.account_id == id; });
    data_.accounts_.erase(it);
    return true;
}

bool BankCommands::add_transaction(const Transaction& transaction) {
    if (transaction.id <= 0 || !BankQueries(data_).find_account(transaction.account_id)
        || !std::isfinite(transaction.amount) || transaction.date.empty()) { return false; }
    return data_.transactions_.emplace(transaction.id, transaction).second;
}

bool BankCommands::update_transaction(const Transaction& transaction) {
    auto it = data_.transactions_.find(transaction.id);
    if (it == data_.transactions_.end() || !BankQueries(data_).find_account(transaction.account_id)
        || !std::isfinite(transaction.amount) || transaction.date.empty()) { return false; }
    it->second = transaction;
    return true;
}

bool BankCommands::delete_transaction(int id) { return data_.transactions_.erase(id) != 0; }

std::size_t BankCommands::delete_accounts(const SearchCriteria& criteria) {
    const auto selected = BankQueries(data_).find_accounts(criteria);
    std::vector<int> ids;
    std::transform(selected.begin(), selected.end(), std::back_inserter(ids),
        [](const Account* account) { return account->get_id(); });
    for (int id : ids) { delete_account(id); }
    return ids.size();
}

const Client* BankQueries::find_client(int id) const {
    const auto it = data_.clients_.find(id);
    return it == data_.clients_.end() ? nullptr : &it->second;
}

const Account* BankQueries::find_account(int id) const {
    const auto it = std::find_if(data_.accounts_.begin(), data_.accounts_.end(),
        [id](const std::unique_ptr<Account>& account) { return account->get_id() == id; });
    return it == data_.accounts_.end() ? nullptr : it->get();
}

const Transaction* BankQueries::find_transaction(int id) const {
    const auto it = data_.transactions_.find(id);
    return it == data_.transactions_.end() ? nullptr : &it->second;
}

const std::map<int, Client>& BankQueries::clients() const { return data_.clients_; }
const std::map<int, Transaction>& BankQueries::transactions() const { return data_.transactions_; }

std::vector<const Account*> BankQueries::find_accounts(const SearchCriteria& criteria) const {
    auto result = all_accounts();
    std::erase_if(result, [&criteria](const Account* account) { return !criteria.matches(*account); });
    return result;
}

std::vector<const Account*> BankQueries::all_accounts() const {
    std::vector<const Account*> result;
    std::transform(data_.accounts_.begin(), data_.accounts_.end(), std::back_inserter(result),
        [](const std::unique_ptr<Account>& account) { return account.get(); });
    return result;
}

std::size_t BankQueries::count_accounts(const SearchCriteria& criteria) const {
    return static_cast<std::size_t>(std::count_if(data_.accounts_.begin(), data_.accounts_.end(),
        [&criteria](const std::unique_ptr<Account>& account) { return criteria.matches(*account); }));
}

double BankQueries::get_total_balance() const {
    return std::accumulate(data_.accounts_.begin(), data_.accounts_.end(), 0.0,
        [](double sum, const std::unique_ptr<Account>& account) { return sum + account->get_balance(); });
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
