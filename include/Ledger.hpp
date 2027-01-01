#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "Order.hpp"
#include "Trade.hpp"

using TraderId = uint32_t;

struct Account {
    int64_t cash = 0, inventory = 0;
};

class Ledger {
    private:
    OrderId nextOrder = 0;
    std::unordered_map<TraderId, Account> traderAccount;
    std::unordered_map<OrderId, TraderId> orderToTrader;

    public:
    OrderId newOrderId(TraderId trader);
    void record(const std::vector<Trade>& trades);
    int64_t pnl(TraderId trader, int64_t trueValue) const;
    const Account* getAccountById(TraderId id) const;
    void addTrader(TraderId trader);
};