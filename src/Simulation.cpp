#include "Simulation.hpp"
#include "PriceTimeStrategy.hpp"
#include <stdexcept>

TraderId Simulation::addTrader(std::unique_ptr<Trader> trader) {
    if (!trader) throw std::invalid_argument("Trader cannot be null");
    ledger.addTrader(nextTraderId);
    traderEntries.push_back(TraderEntry{
        nextTraderId,
        std::move(trader),
        {}
    });
    return nextTraderId++;
}

std::vector<Trade> Simulation::run(uint64_t steps) {
    std::vector<Trade> allTrades;
    for(uint64_t i{0u}; i < steps; i++) {
        trueValue.step(rng);

        for(auto& entry : traderEntries) {
            for(const auto& id : entry.openOrders) {
                book.cancelOrder(id);
            }
            entry.openOrders.clear();

            const MarketView view{book, *ledger.getAccountById(entry.id)};
            const auto requests = entry.trader->act(view, rng);

            for(const auto& req : requests) {
                OrderId id = ledger.newOrderId(entry.id);
                auto trades = engine.processOrder(Order{
                    id,
                    req.side,
                    req.price,
                    req.quantity
                });
                ledger.record(trades);
                entry.openOrders.push_back(id);
                allTrades.insert(allTrades.end(), trades.begin(), trades.end());
            }
        }
    }
    return allTrades;
}

Simulation::Simulation(std::uint64_t seed, Price startValue, Price maxMove)
    : rng(seed),
      trueValue(startValue, maxMove),
      engine(book, std::make_unique<PriceTimeStrategy>()) {}