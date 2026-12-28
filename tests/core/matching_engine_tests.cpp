#include <gtest/gtest.h>
#include "MatchingEngine.hpp"
#include "PriceTimeStrategy.hpp"
#include "test_helpers.hpp"

class MatchingEngineTest : public ::testing::Test {
protected:
    LimitOrderBook book;
    MatchingEngine engine{book, std::make_unique<PriceTimeStrategy>()};
};

TEST_F(MatchingEngineTest, NoCrossRests) {
    engine.processOrder(makeSell(1, 100, 20)).size();

    EXPECT_EQ(engine.processOrder(makeBuy(2, 99, 20)).size(), 0);

    const Order* ask = book.getBestAsk();
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(ask->price, 100);
    EXPECT_EQ(ask->quantity, 20);

    const Order* bid = book.getBestBid();
    ASSERT_NE(bid, nullptr);
    EXPECT_EQ(bid->price, 99);
    EXPECT_EQ(bid->quantity, 20);
}

TEST_F(MatchingEngineTest, ExactFillRemovesBoth) {
    engine.processOrder(makeSell(1, 100, 20)).size();

    auto trades = engine.processOrder(makeBuy(2, 100, 20));
    ASSERT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0], Trade(1u, 2u, 100, 20u));

    EXPECT_EQ(book.getBestAsk(), nullptr);
    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, PartialFillRestsRemainder) {
    engine.processOrder(makeSell(1, 100, 10)).size();

    auto trades = engine.processOrder(makeBuy(2, 100, 15));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, 100, 10));

    EXPECT_EQ(book.getBestAsk(), nullptr);

    const Order* bid = book.getBestBid();
    ASSERT_NE(bid, nullptr);
    EXPECT_EQ(bid->id, 2);
    EXPECT_EQ(bid->quantity, 5);
    EXPECT_EQ(bid->price, 100);
}

TEST_F(MatchingEngineTest, IncomingSmallerLeavesMakerReduced) {
    engine.processOrder(makeSell(1, 100, 20)).size();

    auto trades = engine.processOrder(makeBuy(2, 100, 15));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, 100, 15));

    const Order* ask = book.getBestAsk();
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(ask->quantity, 5);

    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, TradesAtMakerPrice) {
    engine.processOrder(makeSell(1, 100, 10));

    auto trades = engine.processOrder(makeBuy(2, 105, 15));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, 100, 10));

    const Order* bid = book.getBestBid();
    ASSERT_NE(bid, nullptr);
    EXPECT_EQ(bid->id, 2);
    EXPECT_EQ(bid->price, 105);
    EXPECT_EQ(bid->quantity, 5);
}

TEST_F(MatchingEngineTest, SweepsMultipleLevels) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 101, 10));

    auto trades = engine.processOrder(makeBuy(3, 101, 20));
    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0], Trade(1u, 3u, 100, 10));
    EXPECT_EQ(trades[1], Trade(2u, 3u, 101, 10));
}

TEST_F(MatchingEngineTest, StopsAtLimitPrice) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 102, 10));

    auto trades = engine.processOrder(makeBuy(3, 101, 20));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 3u, 100, 10));

    const Order* bid = book.getBestBid();
    ASSERT_NE(bid, nullptr);
    EXPECT_EQ(bid->id, 3);
    EXPECT_EQ(bid->price, 101);
    EXPECT_EQ(bid->quantity, 10);
}

TEST_F(MatchingEngineTest, FifoWithinLevel) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 100, 10));

    auto trades = engine.processOrder(makeBuy(3, 100, 15));
    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0], Trade(1u, 3u, 100, 10));
    EXPECT_EQ(trades[1], Trade(2u, 3u, 100, 5));

    const Order* ask = book.getBestAsk();
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(ask->id, 2u);
    EXPECT_EQ(ask->quantity, 5u);
}

TEST_F(MatchingEngineTest, TradeFieldsCorrect) {
    engine.processOrder(makeBuy(1, 100, 10));

    auto trades = engine.processOrder(makeSell(2, 100, 7));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, 100, 7));
}