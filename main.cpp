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

Transaction read_transaction() {
    Transaction transaction;
    transaction.id = read_id("ID транзакции: ");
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

void print_menu() {
    std::cout << "\n=== БАНК, ВАРИАНТ 19 ===\n"
              << "1. Добавить клиента\n2. Найти клиента\n3. Изменить имя клиента\n"
              << "4. Удалить клиента\n5. Показать клиентов\n"
              << "6. Открыть счёт\n7. Найти счёт\n8. Изменить баланс\n"
              << "9. Удалить счёт\n10. Показать счета\n"
              << "11. Добавить транзакцию\n12. Найти транзакцию\n13. Изменить транзакцию\n"
              << "14. Удалить транзакцию\n15. Показать транзакции\n"
              << "16. Выбрать счета по критерию\n17. Посчитать счета по критерию\n"
              << "18. Общий баланс\n19. Топ-N по балансу\n20. Удалить счета по критерию\n"
              << "0. Выход\nВыбор: ";
}

void run_command(int choice, BankCommands& commands, const BankQueries& queries, const Registry& registry) {
    switch (choice) {
    case 1: {
        const int id = read_id("ID клиента: ");
        print_result(commands.add_client(id, read_name()));
        break;
    }
    case 2: {
        const auto* client = queries.find_client(read_id("ID клиента: "));
        if (client) { std::cout << client->id << ' ' << client->name << '\n'; }
        else { std::cout << "Клиент не найден.\n"; }
        break;
    }
    case 3: {
        const int id = read_id("ID клиента: ");
        print_result(commands.update_client(id, read_name()));
        break;
    }
    case 4: print_result(commands.delete_client(read_id("ID клиента: "))); break;
    case 5:
        for (const auto& [id, client] : queries.clients()) { std::cout << id << ' ' << client.name << '\n'; }
        break;
    case 6: {
        std::cout << "Типы: ";
        for (const auto& [name, factory] : registry.account_types) { std::cout << name << ' '; }
        std::cout << "\nТип: ";
        std::string type;
        if (!(std::cin >> type)) { throw std::invalid_argument("Не введён тип"); }
        const auto it = registry.account_types.find(type);
        if (it == registry.account_types.end()) { throw std::invalid_argument("Неизвестный тип"); }
        const int id = read_id("ID счёта: ");
        const int client = read_id("ID клиента: ");
        const double balance = read_amount("Баланс (долг — отрицательный): ");
        print_result(commands.add_account(it->second(id, balance, client)));
        break;
    }
    case 7: {
        const auto* account = queries.find_account(read_id("ID счёта: "));
        if (account) { account->print_info(std::cout); }
        else { std::cout << "Счёт не найден.\n"; }
        break;
    }
    case 8: {
        const int id = read_id("ID счёта: ");
        print_result(commands.update_balance(id, read_amount("Новый баланс: ")));
        break;
    }
    case 9: print_result(commands.delete_account(read_id("ID счёта: "))); break;
    case 10: print_accounts(queries.all_accounts()); break;
    case 11: print_result(commands.add_transaction(read_transaction())); break;
    case 12: {
        const auto* transaction = queries.find_transaction(read_id("ID транзакции: "));
        if (transaction) { print_transaction(*transaction); }
        else { std::cout << "Транзакция не найдена.\n"; }
        break;
    }
    case 13: print_result(commands.update_transaction(read_transaction())); break;
    case 14: print_result(commands.delete_transaction(read_id("ID транзакции: "))); break;
    case 15:
        for (const auto& [id, transaction] : queries.transactions()) { print_transaction(transaction); }
        break;
    case 16: print_accounts(queries.find_accounts(*read_criteria(registry))); break;
    case 17: {
        const auto criteria = read_criteria(registry);
        std::cout << "Количество: " << queries.count_accounts(*criteria) << '\n';
        break;
    }
    case 18: std::cout << "Общий баланс: " << queries.get_total_balance() << '\n'; break;
    case 19: {
        std::cout << "N: ";
        int count = 0;
        if (!(std::cin >> count) || count < 0) { throw std::invalid_argument("N должно быть неотрицательным"); }
        print_accounts(queries.top_accounts(static_cast<std::size_t>(count)));
        break;
    }
    case 20: {
        const auto criteria = read_criteria(registry);
        std::cout << "Удалено: " << commands.delete_accounts(*criteria) << '\n';
        break;
    }
    default: std::cout << "Неизвестная команда.\n";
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
        print_menu();
        int choice = 0;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) { break; }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Введите номер команды.\n";
            continue;
        }
        if (choice == 0) { break; }
        try {
            run_command(choice, commands, queries, registry);
        } catch (const std::exception& error) {
            std::cout << error.what() << '\n';
            if (std::cin.eof()) { break; }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}
