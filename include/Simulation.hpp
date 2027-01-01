#pragma once
#include "Trader.hpp"
#include "TrueValue.hpp"
#include "MatchingEngine.hpp"
#include "Ledger.hpp"
#include <cstdint>
#include <memory>
#include <vector>

struct TraderEntry {
    TraderId id;
    std::unique_ptr<Trader> trader;
    std::vector<OrderId> openOrders;
};

class Simulation {
    private:
    Rng rng;
    TrueValue trueValue;
    LimitOrderBook book;
    MatchingEngine engine;
    Ledger ledger;
    std::vector<TraderEntry> traderEntries;
    TraderId nextTraderId = 1;

    public:
    Simulation(std::uint64_t seed, Price startValue, Price maxMove);
    Simulation(const Simulation&) = delete;
    TraderId addTrader(std::unique_ptr<Trader>);
    std::vector<Trade> run(uint64_t steps);
    Price getTrueValue() const { return trueValue.value(); }
    int64_t getTraderPnl(TraderId id) const { return ledger.pnl(id, trueValue.value()); }
    const LimitOrderBook& getBook() const { return book; }
};