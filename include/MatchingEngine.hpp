#pragma once
#include "LimitOrderBook.hpp"
#include <memory>
#include "MatchingStrategy.hpp"
#include "Trade.hpp"

class MatchingEngine {
public:
    explicit MatchingEngine(
        LimitOrderBook& book,
        std::unique_ptr<MatchingStrategy> strategy
    );

    std::vector<Trade> processOrder(Order incoming);

    bool canMatch(const Order& incoming, const PriceLevel& opposite);

private:
    LimitOrderBook& orderBook;
    uint64_t counter;
    std::unique_ptr<MatchingStrategy> strategy_;
};