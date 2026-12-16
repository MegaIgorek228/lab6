#include "bank.hpp"
#include "registry.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

int read_id(const char* prompt) {
    std::cout << prompt;
    int id = 0;
    if (!(std::cin >> id) || id <= 0) { throw std::invalid_argument("Нужен положительный ID"); }
    return id;
}

double read_amount(const char* prompt) {
    std::cout << prompt;
    double amount = 0;
    if (!(std::cin >> amount)) { throw std::invalid_argument("Нужно число"); }
    return amount;
}

std::string read_name() {
    std::cout << "Имя: ";
    std::string name;
    if (!std::getline(std::cin >> std::ws, name)) { throw std::invalid_argument("Не введено имя"); }
    return name;
}

Transaction read_transaction(int id) {
    Transaction transaction;
    transaction.id = id;
    transaction.account_id = read_id("ID счёта: ");
    transaction.amount = read_amount("Сумма: ");
    std::cout << "Дата: ";
    if (!(std::cin >> transaction.date)) { throw std::invalid_argument("Не введена дата"); }
    return transaction;
}

void print_transaction(const Transaction& transaction) {
    std::cout << transaction.id << " Счёт: " << transaction.account_id
              << " Сумма: " << transaction.amount << " Дата: " << transaction.date << '\n';
}

void print_accounts(const std::vector<const Account*>& accounts) {
    std::cout << "Счетов: " << accounts.size() << '\n';
    std::for_each(accounts.begin(), accounts.end(),
        [](const Account* account) { account->print_info(std::cout); });
}

void print_result(bool success) {
    std::cout << (success ? "Готово.\n" : "Операция отклонена: проверьте ID и данные.\n");
}

std::unique_ptr<SearchCriteria> read_criteria(const Registry& registry) {
    std::cout << "Критерии: ";
    for (const auto& [name, factory] : registry.criteria) { std::cout << name << ' '; }
    std::cout << "\nВыберите критерий: ";
    std::string name;
    if (!(std::cin >> name)) { throw std::invalid_argument("Не выбран критерий"); }
    const auto it = registry.criteria.find(name);
    if (it == registry.criteria.end()) { throw std::invalid_argument("Неизвестный критерий"); }
    return it->second(std::cin, std::cout);
}

void edit_record(int action, BankCommands& commands, const BankQueries& queries,
                 const Registry& registry) {
    const int table = read_id("1. Клиент  2. Счёт  3. Транзакция\nТаблица: ");
    if (table > 3) throw std::invalid_argument("Нет такой таблицы");
    const int id = read_id("ID записи: ");

    if (action == 2) {
        if (table == 1) {
            const auto* client = queries.find_client(id);
            if (client) std::cout << client->id << ' ' << client->name << '\n';
            else std::cout << "Клиент не найден\n";
        } else if (table == 2) {
            const auto* account = queries.find_account(id);
            if (account) account->print_info(std::cout);
            else std::cout << "Счёт не найден\n";
        } else {
            const auto* transaction = queries.find_transaction(id);
            if (transaction) print_transaction(*transaction);
            else std::cout << "Транзакция не найдена\n";
        }
    } else if (action == 4) {
        if (table == 1) print_result(commands.delete_client(id));
        if (table == 2) print_result(commands.delete_account(id));
        if (table == 3) print_result(commands.delete_transaction(id));
    } else if (table == 1) {
        const auto name = read_name();
        print_result(action == 1 ? commands.add_client(id, name)
                                 : commands.update_client(id, name));
    } else if (table == 3) {
        const auto t = read_transaction(id);
        print_result(action == 1 ? commands.add_transaction(t)
                                 : commands.update_transaction(t));
    } else if (action == 3) {
        print_result(commands.update_balance(id, read_amount("Новый баланс: ")));
    } else {
        std::cout << "Тип счёта: ";
        for (const auto& entry : registry.account_types) std::cout << entry.first << ' ';
        std::string type;
        std::cin >> type;
        auto it = registry.account_types.find(type);
        if (it == registry.account_types.end()) throw std::invalid_argument("Неизвестный тип");
        const int client = read_id("ID клиента: ");
        const double balance = read_amount("Баланс (долг отрицательный): ");
        print_result(commands.add_account(it->second(id, balance, client)));
    }
}

} // namespace

int main() {
    BankData data;
    BankCommands commands(data);
    const BankQueries queries(data);
    const Registry registry = make_registry();
    std::cout << std::fixed << std::setprecision(2);

    while (true) {
        std::cout << "\n1. Создать запись\n2. Найти запись\n3. Изменить запись\n"
                     "4. Удалить запись\n5. Выбрать счета по условию\n"
                     "6. Посчитать счета по условию\n7. Общий баланс\n"
                     "8. Топ-N по балансу\n9. Удалить счета по условию\n0. Выход\nВыбор: ";
        try {
            int action;
            if (!(std::cin >> action)) throw std::invalid_argument("Введите номер");
            if (action == 0) break;
            if (action >= 1 && action <= 4) {
                edit_record(action, commands, queries, registry);
            } else if (action == 7) {
                std::cout << "Общий баланс: " << queries.get_total_balance() << '\n';
            } else if (action == 8) {
                print_accounts(queries.top_accounts(read_id("N: ")));
            } else if (action == 5 || action == 6 || action == 9) {
                const auto filter = read_criteria(registry);
                if (action == 5) print_accounts(queries.find_accounts(*filter));
                if (action == 6) std::cout << "Количество: " << queries.count_accounts(*filter) << '\n';
                if (action == 9) std::cout << "Удалено: " << commands.delete_accounts(*filter) << '\n';
            } else {
                std::cout << "Нет такой команды\n";
            }
        } catch (const std::exception& error) {
            if (std::cin.eof()) break;
            std::cout << error.what() << '\n';
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}
