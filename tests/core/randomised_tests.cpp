
#include <gtest/gtest.h>
#include "MatchingEngine.hpp"
#include "PriceTimeStrategy.hpp"
#include "Ledger.hpp"
#include <Simulation.hpp>
#include <random>

TEST(RandomisedTest, InvariantsHold) {

    LimitOrderBook book;
    MatchingEngine engine{book, std::make_unique<PriceTimeStrategy>()};

    std::map<OrderId, Order> live;

    const uint64_t NTESTS = 1e5;

    std::mt19937_64 rng(42);
    uint64_t totalTrades = 0;
    OrderId nextId = 1;

    auto makePrice = [&](Side s) {
        Price base = (s == Side::BUY) ? 90 : 98;
        return base + static_cast<Price>(rng() % 13);
    };

    for(uint64_t step{0u}; step < NTESTS; step++) {
        SCOPED_TRACE("step " + std::to_string(step));

        uint64_t chance = rng() % 100;
        std::vector<Trade> trades;
        if(live.empty() || chance < 50) {

            Side s = (rng() % 2 == 0) ? Side::SELL : Side::BUY;
            Price p = makePrice(s);

            Quantity q = static_cast<Quantity>(1 + rng() % 100);
            Order order = Order{nextId, s, p, q};
            trades = engine.processOrder(order);
            live[nextId++] = order;
        }
        else if (chance < 70) {

            auto it = std::next(live.begin(), rng() % live.size());
            OrderId id = it->first;

            Price p = makePrice(it->second.side);
            Quantity q = static_cast<Quantity>(rng() % 100);
            auto result = engine.modifyOrder(id, p, q);
            ASSERT_TRUE(result.has_value());
            trades = *result;
            live[id].price = p;
            live[id].quantity = q;
            if(q == 0) {
                live.erase(it);
            }
        }
        else {

            auto it = std::next(live.begin(), rng() % live.size());
            OrderId id = it->first;

            ASSERT_TRUE(book.cancelOrder(id));
            live.erase(it);
        }
        totalTrades += trades.size();
        for (const auto& t : trades) {
            for (OrderId id : {t.makerId, t.takerId}) {
                auto it = live.find(id);
                ASSERT_NE(it, live.end());
                ASSERT_GE(it->second.quantity, t.quantity);
                it->second.quantity -= t.quantity;
                if (it->second.quantity == 0) live.erase(it);
            }
        }
        for(const auto& [id, order] : live) {
            ASSERT_EQ(order.id, id);

            const Order* existing = book.getOrderById(id);
            ASSERT_NE(existing, nullptr);
            ASSERT_EQ(order.price, existing->price);
            ASSERT_EQ(order.quantity, existing->quantity);
            ASSERT_EQ(order.side, existing->side);
        }
        ASSERT_TRUE(book.checkInvariants());
    }
    std::cout << "trades: " << totalTrades << ", still live: " << live.size() << '\n';
    EXPECT_GT(totalTrades, 10000u);
}

TEST(RandomisedTest, PnLAndInventory) {

    Ledger ledger;
    LimitOrderBook book;
    MatchingEngine engine{book, std::make_unique<PriceTimeStrategy>()};

    std::map<OrderId, Order> live;

    const uint64_t NTESTS = 1e5;

    std::mt19937_64 rng(42);
    uint64_t totalTrades = 0;

    auto makePrice = [&](Side s) {
        Price base = (s == Side::BUY) ? 90 : 98;
        return base + static_cast<Price>(rng() % 13);
    };

    ledger.addTrader(1);
    ledger.addTrader(2);
    ledger.addTrader(3);
    ledger.addTrader(4);

    for(uint64_t step{0u}; step < NTESTS; step++) {
        SCOPED_TRACE("step " + std::to_string(step));

        uint64_t chance = rng() % 100;
        std::vector<Trade> trades;
        if(live.empty() || chance < 50) {
            TraderId trader = static_cast<TraderId>(1 + rng() % 4);
            OrderId id = ledger.newOrderId(trader);
            Side s = (rng() % 2 == 0) ? Side::SELL : Side::BUY;
            Price p = makePrice(s);

            Quantity q = static_cast<Quantity>(1 + rng() % 100);
            Order order = Order{id, s, p, q};
            trades = engine.processOrder(order);
            live[id] = order;
        }
        else if (chance < 70) {

            auto it = std::next(live.begin(), rng() % live.size());
            OrderId id = it->first;

            Price p = makePrice(it->second.side);
            Quantity q = static_cast<Quantity>(rng() % 100);
            auto result = engine.modifyOrder(id, p, q);
            ASSERT_TRUE(result.has_value());
            trades = *result;
            live[id].price = p;
            live[id].quantity = q;
            if(q == 0) {
                live.erase(it);
            }
        }
        else {

            auto it = std::next(live.begin(), rng() % live.size());
            OrderId id = it->first;

            ASSERT_TRUE(book.cancelOrder(id));
            live.erase(it);
        }
        totalTrades += trades.size();
        ledger.record(trades);

        for (const auto& t : trades) {
            for (OrderId id : {t.makerId, t.takerId}) {
                auto it = live.find(id);
                ASSERT_NE(it, live.end());
                ASSERT_GE(it->second.quantity, t.quantity);
                it->second.quantity -= t.quantity;
                if (it->second.quantity == 0) live.erase(it);
            }
        }
        for(const auto& [id, order] : live) {
            ASSERT_EQ(order.id, id);

            const Order* existing = book.getOrderById(id);
            ASSERT_NE(existing, nullptr);
            ASSERT_EQ(order.price, existing->price);
            ASSERT_EQ(order.quantity, existing->quantity);
            ASSERT_EQ(order.side, existing->side);
        }
        int64_t totalPnl = 0, totalInv = 0;
        for(int64_t trader(1l); trader <= 4; trader++) {
            totalPnl += ledger.pnl(trader, 105);
            auto acc = ledger.getAccountById(trader);
            ASSERT_NE(acc, nullptr);
            totalInv += acc->inventory;
        }
        ASSERT_EQ(totalPnl, 0l);
        ASSERT_EQ(totalInv, 0l);

        ASSERT_TRUE(book.checkInvariants());
    }
    std::cout << "trades: " << totalTrades << ", still live: " << live.size() << '\n';
    EXPECT_GT(totalTrades, 10000u);
}
class RandomTrader : public Trader {
public:
    std::vector<OrderRequest> act(const MarketView& view, Rng& rng) override {
        Side s = (rng() % 2 == 0) ? Side::SELL : Side::BUY;
        Price p = static_cast<Price>(10000 - rng() % 11);
        Quantity q = static_cast<Quantity>(rng() % 10 + 1);
        return std::vector<OrderRequest>{OrderRequest{s, p, q}};
    }
};
TEST(RandomisedTest, SameSeedSameTrades) {
    Simulation sim1(42, 10000, 100);
    Simulation sim2(42, 10000, 100);
    TraderId id1 = sim1.addTrader(std::make_unique<RandomTrader>());
    TraderId id2 = sim2.addTrader(std::make_unique<RandomTrader>());
    auto trades1 = sim1.run(10000);
    auto trades2 = sim2.run(10000);

    EXPECT_EQ(sim1.getTraderPnl(id1), sim1.getTraderPnl(id2));
    EXPECT_EQ(sim1.getTrueValue(), sim2.getTrueValue());
}

TEST(RandomisedTest, PnlIsZero) {
    Simulation sim(42, 10000, 1);
    std::vector<TraderId> ids;
    for (int i = 0; i < 4; ++i) {
        ids.push_back(sim.addTrader(std::make_unique<RandomTrader>()));
    }

    int64_t tradeCount;
    for(int step{0}; step < 10000; step++) {
        tradeCount += sim.run(1).size();
        int64_t total = 0;
        for (TraderId id : ids) total += sim.getTraderPnl(id);
        ASSERT_EQ(total, 0) << "step " << step;
    }
    EXPECT_GT(tradeCount, 100);
}

TEST(RandomisedTest, PastOrdersCancel) {
    class DumbTrader : public Trader {
    public:
        std::vector<OrderRequest> act(const MarketView& view, Rng& rng) override {
            return std::vector<OrderRequest>{OrderRequest{Side::BUY, 9990, 5}};
        }
    };


    Simulation sim(42, 10000, 1);
    sim.addTrader(std::make_unique<DumbTrader>());
    sim.run(3);
    EXPECT_EQ(sim.getBook().getTotalBidQuantity(9990), 5);
}