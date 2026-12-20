#include <gtest/gtest.h>
#include <memory>
#include "LimitOrderBook.hpp"

class LimitOrderBookTest : public ::testing::Test {
protected:
    LimitOrderBook book;
};

namespace {
    Order makeBuy(OrderId id, Price price, Quantity qty) {
        return Order{
            .id = id,
            .side = Side::BUY,
            .price = price,
            .quantity = qty
        };
    }

    Order makeSell(OrderId id, Price price, Quantity qty) {
        return Order{
            .id = id,
            .side = Side::SELL,
            .price = price,
            .quantity = qty
        };
    }
}

TEST_F(LimitOrderBookTest, EmptyBookHasNoBestLevels) {
    EXPECT_EQ(book.getBestBidLevel(), nullptr);
    EXPECT_EQ(book.getBestAskLevel(), nullptr);
}

TEST_F(LimitOrderBookTest, BestAskReturnsLowestPrice) {
    book.addOrder(makeSell(1, 10500, 100));
    book.addOrder(makeSell(2, 10300, 200));
    book.addOrder(makeSell(3, 10400, 150));

    const auto* bestAsk = book.getBestAskLevel();

    ASSERT_NE(bestAsk, nullptr);
    EXPECT_EQ(bestAsk->price, 10300);
}

TEST_F(LimitOrderBookTest, BidAndAskSidesAreIndependent) {
    book.addOrder(makeBuy(1, 10000, 100));

    EXPECT_NE(book.getBestBidLevel(), nullptr);
    EXPECT_EQ(book.getBestAskLevel(), nullptr);

    book.addOrder(makeSell(2, 10100, 100));

    EXPECT_NE(book.getBestBidLevel(), nullptr);
    EXPECT_NE(book.getBestAskLevel(), nullptr);
}

TEST_F(LimitOrderBookTest, OrdersAtSamePriceSharePriceLevel) {
    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10000, 200));
    book.addOrder(makeBuy(3, 10000, 300));

    const auto* bestBid = book.getBestBidLevel();

    ASSERT_NE(bestBid, nullptr);
    EXPECT_EQ(bestBid->orders.size(), 3);
}

TEST_F(LimitOrderBookTest, OrdersAtSamePricePreserveFIFO) {
    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10000, 200));
    book.addOrder(makeBuy(3, 10000, 300));

    const auto* bestBid = book.getBestBidLevel();

    ASSERT_NE(bestBid, nullptr);

    auto it = bestBid->orders.begin();

    ASSERT_NE(it, bestBid->orders.end());
    EXPECT_EQ(it->id, 1);

    ++it;
    ASSERT_NE(it, bestBid->orders.end());
    EXPECT_EQ(it->id, 2);

    ++it;
    ASSERT_NE(it, bestBid->orders.end());
    EXPECT_EQ(it->id, 3);
}

TEST_F(LimitOrderBookTest, BestBidReturnsHighestPrice) {

    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10200, 200));
    book.addOrder(makeBuy(3, 10100, 150));

    const auto* bestBid = book.getBestBidLevel();

    ASSERT_NE(bestBid, nullptr);

    EXPECT_EQ(bestBid->price, 10200);
}

TEST_F(LimitOrderBookTest, CancelExistingOrder) {
    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10200, 200));
    book.addOrder(makeBuy(3, 10100, 150));

    book.cancelOrder(2);

    EXPECT_EQ(book.getOrderById(2), nullptr);

    ASSERT_NE(book.getOrderById(1), nullptr);
    ASSERT_NE(book.getOrderById(3), nullptr);

    const auto* bestBid = book.getBestBidLevel();

    ASSERT_NE(bestBid, nullptr);
    EXPECT_EQ(bestBid->price, 10100);
}

TEST_F(LimitOrderBookTest, CancelUnknownOrder) {
    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10200, 200));
    book.addOrder(makeBuy(3, 10100, 150));

    EXPECT_FALSE(book.cancelOrder(4));
}

TEST_F(LimitOrderBookTest, CancelOrderTwice) {
    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10200, 200));
    book.addOrder(makeBuy(3, 10100, 150));

    ASSERT_TRUE(book.cancelOrder(2));
    EXPECT_FALSE(book.cancelOrder(2));

    EXPECT_EQ(book.getOrderById(2), nullptr);

    EXPECT_NE(book.getOrderById(1), nullptr);
    EXPECT_NE(book.getOrderById(3), nullptr);
}

TEST_F(LimitOrderBookTest, CancelFirstFIFOOrder) {
    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10000, 200));
    book.addOrder(makeBuy(3, 10000, 150));

    const auto* level = book.getBestBidLevel();

    ASSERT_NE(level, nullptr);
    ASSERT_EQ(level->orders.front().id, 1);

    ASSERT_TRUE(book.cancelOrder(1));

    level = book.getBestBidLevel();

    ASSERT_NE(level, nullptr);
    ASSERT_EQ(level->orders.size(), 2);

    EXPECT_EQ(level->orders.front().id, 2);
    EXPECT_EQ(level->orders.back().id, 3);

    EXPECT_EQ(book.getOrderById(1), nullptr);
}

TEST_F(LimitOrderBookTest, CancelLastOrder) {
    book.addOrder(makeBuy(1, 10000, 150));
    book.addOrder(makeBuy(2, 10000, 150));
    book.addOrder(makeBuy(3, 10000, 150));

    auto level = book.getBestBidLevel();

    ASSERT_NE(level, nullptr);
    ASSERT_FALSE(level->orders.empty());

    OrderId lastOrderId = level->orders.back().id;

    ASSERT_TRUE(book.cancelOrder(lastOrderId));

    level = book.getBestBidLevel();

    ASSERT_NE(level, nullptr);
    EXPECT_EQ(level->orders.size(), 2);
    EXPECT_EQ(level->orders.back().id, 2);
    EXPECT_EQ(book.getOrderById(3), nullptr);
}

TEST_F(LimitOrderBookTest, CancelMiddleFIFOOrder) {
    book.addOrder(makeBuy(1, 10000, 100));
    book.addOrder(makeBuy(2, 10000, 200));
    book.addOrder(makeBuy(3, 10000, 150));

    ASSERT_TRUE(book.cancelOrder(2));

    const auto* level = book.getBestBidLevel();

    ASSERT_NE(level, nullptr);
    ASSERT_EQ(level->orders.size(), 2);

    EXPECT_EQ(level->orders.front().id, 1);
    EXPECT_EQ(level->orders.back().id, 3);

    EXPECT_EQ(book.getOrderById(2), nullptr);
}

TEST_F(LimitOrderBookTest, CancelOnlyOrderAtPriceLevel) {
    book.addOrder(makeBuy(3, 10000, 150));

    ASSERT_TRUE(book.cancelOrder(3));

    EXPECT_EQ(book.getOrderById(3), nullptr);
    EXPECT_EQ(book.getBestBid(), nullptr);
    EXPECT_EQ(book.getBestBidLevel(), nullptr);
}

TEST_F(LimitOrderBookTest, CancelBestPrice) {
    book.addOrder(makeBuy(1, 10000, 150));
    book.addOrder(makeBuy(2, 10200, 150));

    book.cancelOrder(2);
    ASSERT_EQ(book.getBestBidLevel()->price, 10000);
}

TEST_F(LimitOrderBookTest, CancelAllOrdersOnSide) {
    book.addOrder(makeBuy(1, 10000, 150));
    book.addOrder(makeBuy(2, 10200, 150));

    book.cancelOrder(2);
    book.cancelOrder(1);
    ASSERT_EQ(book.getBestBid(), nullptr);
    ASSERT_EQ(book.getBestBidLevel(), nullptr);
}
