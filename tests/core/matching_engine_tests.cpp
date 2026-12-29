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
    engine.processOrder(makeSell(1, 100, 20));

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

TEST_F(MatchingEngineTest, NoCrossRestsMirror) {
    engine.processOrder(makeBuy(1, 99, 20));

    EXPECT_EQ(engine.processOrder(makeSell(2, 100, 20)).size(), 0);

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
    engine.processOrder(makeSell(1, 100, 20));

    auto trades = engine.processOrder(makeBuy(2, 100, 20));
    ASSERT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0], Trade(1u, 2u, Side::BUY, 100, 20u));

    EXPECT_EQ(book.getBestAsk(), nullptr);
    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, PartialFillRestsRemainder) {
    engine.processOrder(makeSell(1, 100, 10));

    auto trades = engine.processOrder(makeBuy(2, 100, 15));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, Side::BUY, 100, 10));

    EXPECT_EQ(book.getBestAsk(), nullptr);

    const Order* bid = book.getBestBid();
    ASSERT_NE(bid, nullptr);
    EXPECT_EQ(bid->id, 2);
    EXPECT_EQ(bid->quantity, 5);
    EXPECT_EQ(bid->price, 100);
}

TEST_F(MatchingEngineTest, IncomingSmallerLeavesMakerReduced) {
    engine.processOrder(makeSell(1, 100, 20));

    auto trades = engine.processOrder(makeBuy(2, 100, 15));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, Side::BUY, 100, 15));

    const Order* ask = book.getBestAsk();
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(ask->quantity, 5);

    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, TradesAtMakerPrice) {
    engine.processOrder(makeSell(1, 100, 10));

    auto trades = engine.processOrder(makeBuy(2, 105, 15));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, Side::BUY, 100, 10));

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
    EXPECT_EQ(trades[0], Trade(1u, 3u, Side::BUY, 100, 10));
    EXPECT_EQ(trades[1], Trade(2u, 3u, Side::BUY, 101, 10));

    EXPECT_EQ(book.getBestAsk(), nullptr);
    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, StopsAtLimitPrice) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 102, 10));

    auto trades = engine.processOrder(makeBuy(3, 101, 20));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 3u, Side::BUY, 100, 10));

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
    EXPECT_EQ(trades[0], Trade(1u, 3u, Side::BUY, 100, 10));
    EXPECT_EQ(trades[1], Trade(2u, 3u, Side::BUY, 100, 5));

    const Order* ask = book.getBestAsk();
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(ask->id, 2u);
    EXPECT_EQ(ask->quantity, 5u);
}

TEST_F(MatchingEngineTest, TradeFieldsCorrect) {
    engine.processOrder(makeBuy(1, 100, 10));

    auto trades = engine.processOrder(makeSell(2, 100, 7));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0], Trade(1u, 2u, Side::SELL, 100, 7));
}

TEST_F(MatchingEngineTest, RejectsZeroQuantity) {
    engine.processOrder(makeSell(1, 100, 10));

    EXPECT_THROW(engine.processOrder(makeBuy(2, 100, 0)), std::invalid_argument);

    EXPECT_EQ(book.getTotalAskQuantity(100), 10u);
    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, RejectsNonPositivePrice) {
    engine.processOrder(makeSell(1, 100, 10));

    EXPECT_THROW(engine.processOrder(makeBuy(2, -10, 10)), std::invalid_argument);

    EXPECT_EQ(book.getTotalAskQuantity(100), 10u);
    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, RejectsDuplicateId) {
    engine.processOrder(makeSell(1, 100, 10));

    EXPECT_THROW(engine.processOrder(makeBuy(1, 100, 10)), std::invalid_argument);

    EXPECT_EQ(book.getTotalAskQuantity(100), 10u);
    EXPECT_EQ(book.getBestBid(), nullptr);
}

TEST_F(MatchingEngineTest, ModifyUnknownIdReturnsNullopt) {
    engine.processOrder(makeSell(1, 100, 10));

    auto trades = engine.modifyOrder(2, 100, 20);
    EXPECT_EQ(trades, std::nullopt);
}

TEST_F(MatchingEngineTest, ModifyToZeroCancels) {
    engine.processOrder(makeSell(1, 100, 10));
    auto trades = engine.modifyOrder(1, 100, 0);

    ASSERT_NE(trades, std::nullopt);
    EXPECT_EQ(trades->size(), 0u);

    const Order* ask = book.getBestAsk();
    EXPECT_EQ(ask, nullptr);
}

TEST_F(MatchingEngineTest, ReduceKeepsPriority) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 100, 10));

    auto modifyTrades = engine.modifyOrder(1, 100, 5);
    ASSERT_NE(modifyTrades, std::nullopt);
    EXPECT_EQ(modifyTrades->size(), 0u);

    auto trades = engine.processOrder(makeBuy(3, 100, 5));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 1);
}

TEST_F(MatchingEngineTest, IncreaseLosesPriority) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 100, 10));

    auto modifyTrades = engine.modifyOrder(1, 100, 15);
    ASSERT_NE(modifyTrades, std::nullopt);
    EXPECT_EQ(modifyTrades->size(), 0u);

    auto trades = engine.processOrder(makeBuy(3, 100, 5));
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 2);
}

TEST_F(MatchingEngineTest, PriceChangeRests) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 100, 10));

    auto modifyTrades = engine.modifyOrder(1, 99, 10);
    ASSERT_NE(modifyTrades, std::nullopt);
    EXPECT_EQ(modifyTrades->size(), 0u);

    const Order* ask = book.getBestAsk();
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(ask->id, 1);
    EXPECT_EQ(ask->price, 99);
    EXPECT_EQ(ask->quantity, 10);
}

TEST_F(MatchingEngineTest, ModifyThatCrossesTrades) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeBuy(2, 95, 10));

    auto modifyTrades = engine.modifyOrder(2, 105, 10);
    ASSERT_NE(modifyTrades, std::nullopt);
    ASSERT_EQ(modifyTrades->size(), 1u);
    EXPECT_EQ((*modifyTrades)[0], Trade(1u, 2u, Side::BUY, 100, 10));
}

TEST_F(MatchingEngineTest, InvalidModifyLeavesOrderIntact) {
    engine.processOrder(makeSell(1, 100, 10));


    EXPECT_THROW(engine.modifyOrder(1, 0, 10), std::invalid_argument);
    const Order* ask = book.getBestAsk();
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(ask->id, 1);
    EXPECT_EQ(ask->price, 100);
    EXPECT_EQ(ask->quantity, 10);
}

TEST_F(MatchingEngineTest, LevelTotalsMatchAfterFills) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 100, 15));
    engine.processOrder(makeSell(3, 100, 20));

    auto trades = engine.processOrder(makeBuy(4, 102, 30));
    EXPECT_EQ(trades.size(), 3u);

    EXPECT_EQ(book.getTotalAskQuantity(100), 15);
}

TEST_F(MatchingEngineTest, SequenceNrStartsFromZero) {
    engine.processOrder(makeSell(1, 100, 10));
    engine.processOrder(makeSell(2, 100, 15));

    const Order* firstOrder = book.getOrderById(1);
    ASSERT_NE(firstOrder, nullptr);
    EXPECT_EQ(book.getOrderById(1)->sequenceNumber, 0);
    const Order* secondOrder = book.getOrderById(2);
    ASSERT_NE(secondOrder, nullptr);
    EXPECT_EQ(book.getOrderById(2)->sequenceNumber, 1);
}