#pragma once

#include "bank.hpp"

#include <functional>
#include <iosfwd>

using AccountFactory = std::function<std::unique_ptr<Account>(int, double, int)>;
using CriteriaFactory = std::function<std::unique_ptr<SearchCriteria>(std::istream&, std::ostream&)>;

struct Registry {
    std::map<std::string, AccountFactory> account_types;
    std::map<std::string, CriteriaFactory> criteria;
};

Registry make_registry();
