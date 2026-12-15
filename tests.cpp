#include "bank.hpp"
#include "registry.hpp"

#include <gtest/gtest.h>
#include <limits>
#include <sstream>

namespace {

BankData make_bank() {
    BankData data;
    BankCommands commands(data);
    const BankQueries queries(data);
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
    ASSERT_TRUE(commands.add_client(1, "Иван"));
    EXPECT_EQ(queries.find_client(1)->name, "Иван");
    ASSERT_TRUE(commands.update_client(1, "Иван Петров"));
    EXPECT_EQ(queries.find_client(1)->name, "Иван Петров");
    EXPECT_TRUE(commands.delete_client(1));
    EXPECT_EQ(queries.find_client(1), nullptr);
}

TEST(BankTest, DuplicateClientDoesNotOverwriteName) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_FALSE(commands.add_client(1, "Другой"));
    EXPECT_EQ(queries.find_client(1)->name, "Иван");
}

TEST(BankTest, RejectsInvalidClient) {
    BankData data;
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_FALSE(commands.add_client(0, "Имя"));
    EXPECT_FALSE(commands.add_client(1, ""));
    EXPECT_FALSE(commands.update_client(7, "Имя"));
}

TEST(BankTest, ClientWithAccountsCannotBeDeleted) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_FALSE(commands.delete_client(1));
    EXPECT_NE(queries.find_client(1), nullptr);
}

TEST(BankTest, AccountCrud) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    ASSERT_NE(queries.find_account(1), nullptr);
    EXPECT_EQ(queries.find_account(1)->get_client_id(), 1);
    ASSERT_TRUE(commands.update_balance(1, 1500));
    EXPECT_DOUBLE_EQ(queries.find_account(1)->get_balance(), 1500);
    EXPECT_TRUE(commands.delete_account(1));
    EXPECT_EQ(queries.find_account(1), nullptr);
}

TEST(BankTest, AccountRequiresExistingClientAndUniqueId) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_FALSE(commands.add_account(std::make_unique<CurrentAccount>(7, 0, 99)));
    EXPECT_FALSE(commands.add_account(std::make_unique<CurrentAccount>(1, 0, 1)));
    EXPECT_FALSE(commands.add_account(nullptr));
    EXPECT_EQ(queries.all_accounts().size(), 3U);
}

TEST(BankTest, RejectsNonFiniteBalance) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_FALSE(commands.update_balance(1, std::numeric_limits<double>::quiet_NaN()));
    EXPECT_FALSE(commands.update_balance(1, std::numeric_limits<double>::infinity()));
    EXPECT_DOUBLE_EQ(queries.find_account(1)->get_balance(), 1000);
}

TEST(BankTest, MissingRecordsAreHandled) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_EQ(queries.find_client(99), nullptr);
    EXPECT_EQ(queries.find_account(99), nullptr);
    EXPECT_EQ(queries.find_transaction(99), nullptr);
    EXPECT_FALSE(commands.delete_client(99));
    EXPECT_FALSE(commands.delete_account(99));
    EXPECT_FALSE(commands.update_balance(99, 0));
    EXPECT_FALSE(commands.delete_transaction(99));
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

TEST(BankTest, NoMatchesGivesEmptySelection) {
    const auto data = make_bank();
    const BankQueries queries(data);
    EXPECT_TRUE(queries.find_accounts(SearchByType("Unknown")).empty());
    EXPECT_EQ(queries.count_accounts(SearchByMinBalance(10000)), 0U);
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

TEST(BankTest, EmptyBankQueries) {
    const BankData data;
    const BankQueries queries(data);
    EXPECT_DOUBLE_EQ(queries.get_total_balance(), 0);
    EXPECT_TRUE(queries.top_accounts(5).empty());
    EXPECT_EQ(queries.count_accounts(SearchByMinBalance(0)), 0U);
}

TEST(BankTest, TransactionCrud) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    ASSERT_TRUE(commands.add_transaction({1, 1, 100, "2026-12-07"}));
    EXPECT_DOUBLE_EQ(queries.find_transaction(1)->amount, 100);
    ASSERT_TRUE(commands.update_transaction({1, 2, -50, "2026-12-08"}));
    EXPECT_EQ(queries.find_transaction(1)->account_id, 2);
    EXPECT_DOUBLE_EQ(queries.find_transaction(1)->amount, -50);
    EXPECT_TRUE(commands.delete_transaction(1));
    EXPECT_EQ(queries.find_transaction(1), nullptr);
}

TEST(BankTest, InvalidTransactionDoesNotChangeTable) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    EXPECT_FALSE(commands.add_transaction({1, 99, 100, "2026-12-07"}));
    EXPECT_FALSE(commands.add_transaction({1, 1, 100, ""}));
    EXPECT_FALSE(commands.add_transaction({0, 1, 100, "date"}));
    EXPECT_FALSE(commands.update_transaction({1, 1, 100, "date"}));
    EXPECT_TRUE(queries.transactions().empty());
}

TEST(BankTest, DuplicateTransactionIsRejected) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    ASSERT_TRUE(commands.add_transaction({1, 1, 100, "date"}));
    EXPECT_FALSE(commands.add_transaction({1, 2, 900, "date"}));
    EXPECT_DOUBLE_EQ(queries.find_transaction(1)->amount, 100);
}

TEST(BankTest, DeletingAccountRemovesOnlyRelatedTransactions) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    commands.add_transaction({1, 1, 100, "date"});
    commands.add_transaction({2, 2, 200, "date"});
    EXPECT_TRUE(commands.delete_account(1));
    EXPECT_EQ(queries.find_transaction(1), nullptr);
    EXPECT_NE(queries.find_transaction(2), nullptr);
}

TEST(BankTest, DeletesByPolymorphicCriterion) {
    auto data = make_bank();
    BankCommands commands(data);
    const BankQueries queries(data);
    commands.add_transaction({1, 2, 100, "date"});
    EXPECT_EQ(commands.delete_accounts(SearchByMinBalance(1000)), 2U);
    ASSERT_EQ(queries.all_accounts().size(), 1U);
    EXPECT_EQ(queries.all_accounts()[0]->get_id(), 3);
    EXPECT_TRUE(queries.transactions().empty());
}

TEST(RegistryTest, CreatesAllAccountTypes) {
    const auto registry = make_registry();
    for (const auto& [name, factory] : registry.account_types) {
        EXPECT_EQ(factory(1, 100, 1)->get_type(), name);
    }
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

TEST(RegistryTest, SupportsNewAccountAndCriterionWithoutBankChanges) {
    class BonusAccount : public Account {
    public:
        using Account::Account;
        std::string get_type() const override { return "Bonus"; }
        double annual_interest() const override { return 100; }
    };
    class NegativeBalance : public SearchCriteria {
    public:
        bool matches(const Account& account) const override { return account.get_balance() < 0; }
    };
    auto registry = make_registry();
    registry.account_types.emplace("Bonus", [](int id, double balance, int client) { return std::make_unique<BonusAccount>(id, balance, client); });
    registry.criteria.emplace("negative", [](std::istream&, std::ostream&) { return std::make_unique<NegativeBalance>(); });
    BankData data;
    BankCommands commands(data);
    const BankQueries queries(data);
    commands.add_client(1, "Имя");
    ASSERT_TRUE(commands.add_account(registry.account_types.at("Bonus")(1, -50, 1)));
    std::istringstream input;
    std::ostringstream output;
    const auto criterion = registry.criteria.at("negative")(input, output);
    ASSERT_EQ(queries.find_accounts(*criterion).size(), 1U);
    EXPECT_DOUBLE_EQ(queries.find_account(1)->annual_interest(), 100);
}
