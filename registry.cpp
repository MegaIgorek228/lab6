#include "registry.hpp"

#include <cmath>
#include <istream>
#include <ostream>
#include <stdexcept>

Registry make_registry() {
    Registry registry;
    registry.account_types.emplace("Current", [](int id, double balance, int client) { return std::make_unique<CurrentAccount>(id, balance, client); });
    registry.account_types.emplace("Savings", [](int id, double balance, int client) { return std::make_unique<SavingsAccount>(id, balance, client); });
    registry.account_types.emplace("Credit", [](int id, double balance, int client) { return std::make_unique<CreditAccount>(id, balance, client); });

    registry.criteria.emplace("type", [](std::istream& in, std::ostream& out) {
        out << "Тип счёта: ";
        std::string type;
        if (!(in >> type)) { throw std::invalid_argument("Не введён тип"); }
        return std::make_unique<SearchByType>(type);
    });
    registry.criteria.emplace("balance", [](std::istream& in, std::ostream& out) {
        out << "Минимальный баланс: ";
        double balance = 0;
        if (!(in >> balance) || !std::isfinite(balance)) {
            throw std::invalid_argument("Некорректный баланс");
        }
        return std::make_unique<SearchByMinBalance>(balance);
    });
    return registry;
}
