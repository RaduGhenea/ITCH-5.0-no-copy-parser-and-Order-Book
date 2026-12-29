#pragma once
#include "LimitOrderBook.hpp"
#include <memory>
#include <optional>
#include <vector>
#include "MatchingStrategy.hpp"
#include "Trade.hpp"

class MatchingEngine {
public:
    explicit MatchingEngine(
        LimitOrderBook& book,
        std::unique_ptr<MatchingStrategy> strategy
    );

    std::vector<Trade> processOrder(Order incoming);
    std::optional<std::vector<Trade>> modifyOrder(OrderId id, Price price, Quantity qty);

    bool canMatch(const Order& incoming, const PriceLevel& opposite);

private:
    LimitOrderBook& orderBook;
    std::unique_ptr<MatchingStrategy> strategy_;
    uint64_t counter = 0;
};