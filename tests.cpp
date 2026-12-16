#include "bank.hpp"
#include "registry.hpp"

#include <gtest/gtest.h>
#include <stdexcept>
#include <sstream>

namespace {

BankData make_bank() {
    BankData data;
    BankCommands commands(data);
    commands.add_client(1, "Иван");
    commands.add_client(2, "Мария");
    commands.add_account(std::make_unique<CurrentAccount>(1, 1000, 1));
    commands.add_account(std::make_unique<SavingsAccount>(2, 5000, 2));
    commands.add_account(std::make_unique<CreditAccount>(3, -2000, 1));
    return data;
}

} // namespace

TEST(BankTest, ClientCrud) {
    BankData data;
    BankCommands commands(data);
    const BankQueries queries(data);
    commands.add_client(1, "Иван");
    EXPECT_EQ(queries.find_client(1)->name, "Иван");
    commands.update_client(1, "Иван Петров");
    EXPECT_EQ(queries.find_client(1)->name, "Иван Петров");
    commands.delete_client(1);
    EXPECT_EQ(queries.find_client(1), nullptr);
}

TEST(BankTest, ClientWithAccountsCannotBeDeleted) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_THROW(commands.delete_client(1), std::invalid_argument);
    EXPECT_NE(queries.find_client(1), nullptr);
}

TEST(BankTest, AccountCrud) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    ASSERT_NE(queries.find_account(1), nullptr);
    EXPECT_EQ(queries.find_account(1)->get_client_id(), 1);
    commands.update_balance(1, 1500);
    EXPECT_DOUBLE_EQ(queries.find_account(1)->get_balance(), 1500);
    commands.delete_account(1);
    EXPECT_EQ(queries.find_account(1), nullptr);
}

TEST(BankTest, AccountRequiresExistingClientAndUniqueId) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_THROW(commands.add_account(std::make_unique<CurrentAccount>(7, 0, 99)), std::invalid_argument);
    EXPECT_THROW(commands.add_account(std::make_unique<CurrentAccount>(1, 0, 1)), std::invalid_argument);
    EXPECT_THROW(commands.add_account(nullptr), std::invalid_argument);
    EXPECT_EQ(queries.all_accounts().size(), 3U);
}

TEST(AccountTest, TypesHaveDifferentBehavior) {
    CurrentAccount current(1, 1000, 1);
    SavingsAccount savings(2, 1000, 1);
    CreditAccount credit(3, -1000, 1);
    EXPECT_DOUBLE_EQ(current.annual_interest(), 0);
    EXPECT_DOUBLE_EQ(savings.annual_interest(), 50);
    EXPECT_DOUBLE_EQ(credit.annual_interest(), 200);
    credit.set_balance(1000);
    EXPECT_DOUBLE_EQ(credit.annual_interest(), 0);
}

TEST(BankTest, SelectsByType) {
    const auto data = make_bank();
    const BankQueries queries(data);
    const auto selected = queries.find_accounts(SearchByType("Savings"));
    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected[0]->get_id(), 2);
}

TEST(BankTest, BalanceCriterionIncludesBoundary) {
    const auto data = make_bank();
    const BankQueries queries(data);
    const auto selected = queries.find_accounts(SearchByMinBalance(1000));
    EXPECT_EQ(selected.size(), 2U);
    EXPECT_EQ(queries.count_accounts(SearchByMinBalance(1000)), 2U);
}

TEST(BankTest, SumsBalancesIncludingDebt) {
    const auto data = make_bank();
    const BankQueries queries(data);
    EXPECT_DOUBLE_EQ(queries.get_total_balance(), 4000);
}

TEST(BankTest, TopAccountsAreSortedAndLimited) {
    const auto data = make_bank();
    const BankQueries queries(data);
    const auto top = queries.top_accounts(2);
    ASSERT_EQ(top.size(), 2U);
    EXPECT_EQ(top[0]->get_id(), 2);
    EXPECT_EQ(top[1]->get_id(), 1);
    EXPECT_TRUE(queries.top_accounts(0).empty());
    EXPECT_EQ(queries.top_accounts(100).size(), 3U);
    EXPECT_EQ(queries.all_accounts()[0]->get_id(), 1);
}

TEST(BankTest, TransactionCrud) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    commands.add_transaction({1, 1, 100, "2026-12-07"});
    EXPECT_DOUBLE_EQ(queries.find_transaction(1)->amount, 100);
    commands.update_transaction({1, 2, -50, "2026-12-08"});
    EXPECT_EQ(queries.find_transaction(1)->account_id, 2);
    EXPECT_DOUBLE_EQ(queries.find_transaction(1)->amount, -50);
    commands.delete_transaction(1);
    EXPECT_EQ(queries.find_transaction(1), nullptr);
}

TEST(BankTest, DeletesByPolymorphicCriterion) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    commands.add_transaction({1, 2, 100, "date"});
    const SearchByMinBalance filter(1000);
    EXPECT_EQ(queries.count_accounts(filter), 2U);
    commands.delete_accounts(filter);
    EXPECT_EQ(queries.count_accounts(filter), 0U);
    ASSERT_EQ(queries.all_accounts().size(), 1U);
    EXPECT_EQ(queries.all_accounts()[0]->get_id(), 3);
    EXPECT_EQ(queries.find_transaction(1), nullptr);
}

TEST(RegistryTest, ReadsRegisteredCriteria) {
    const auto registry = make_registry();
    std::istringstream input("Savings 1000");
    std::ostringstream output;
    const auto type = registry.criteria.at("type")(input, output);
    const auto balance = registry.criteria.at("balance")(input, output);
    const SavingsAccount account(1, 1000, 1);
    EXPECT_TRUE(type->matches(account));
    EXPECT_TRUE(balance->matches(account));
}

