#include <gtest/gtest.h>
#include "MatchingEngine.hpp"
#include "PriceTimeStrategy.hpp"
#include "test_helpers.hpp"
#include "Ledger.hpp"

class LedgerTest : public ::testing::Test {
protected:
    Ledger ledger;
    LimitOrderBook book;
    MatchingEngine engine{book, std::make_unique<PriceTimeStrategy>()};
};

TEST_F(LedgerTest, BaseFunctionality) {
    ledger.addTrader(1);
    ledger.addTrader(2);
    ledger.addTrader(3);

    ledger.record(engine.processOrder(makeSell(ledger.newOrderId(1), 101, 10)));
    auto account1 = ledger.getAccountById(1);
    ASSERT_NE(account1, nullptr);

    ledger.record(engine.processOrder(makeBuy(ledger.newOrderId(2), 103, 4)));
    auto account2 = ledger.getAccountById(2);
    ASSERT_NE(account2, nullptr);
    EXPECT_EQ(account2->cash, -404);
    EXPECT_EQ(account2->inventory, 4);

    EXPECT_EQ(account1->cash, 404);
    EXPECT_EQ(account1->inventory, -4);

    ledger.record(engine.processOrder(makeBuy(ledger.newOrderId(1), 99, 5)));
    EXPECT_EQ(account1->cash, 404);
    EXPECT_EQ(account1->inventory, -4);

    ledger.record(engine.processOrder(makeSell(ledger.newOrderId(3), 98, 5)));
    auto account3 = ledger.getAccountById(3);
    ASSERT_NE(account3, nullptr);
    EXPECT_EQ(account3->cash, 495);
    EXPECT_EQ(account3->inventory, -5);

    EXPECT_EQ(account1->cash, -91);
    EXPECT_EQ(account1->inventory, 1);

    EXPECT_EQ(ledger.pnl(1, 105), 14);
    EXPECT_EQ(ledger.pnl(2, 105), 16);
    EXPECT_EQ(ledger.pnl(3, 105), -30);
}