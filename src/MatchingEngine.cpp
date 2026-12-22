#include "MatchingEngine.hpp"
#include <memory>

MatchingEngine::MatchingEngine(
    LimitOrderBook& book,
    std::unique_ptr<MatchingStrategy> strategy
) : orderBook(book), strategy_(std::move(strategy)) {}

std::vector<Trade> MatchingEngine::processOrder(Order incoming) {
    if(incoming.quantity == 0) {
        throw std::invalid_argument("Order quantity cannot be 0");
    }
    if(incoming.price < 0) {
        throw std::invalid_argument("Order price cannot be negative");
    }
    if(orderBook.contains(incoming.id)) {
        throw std::invalid_argument("Id already in orderbook");
    }

    incoming.sequenceNumber = counter;
    counter++;

    std::vector<Trade> result;
    while(incoming.quantity > 0) {
        const PriceLevel* bestLevel =
        (incoming.side == Side::SELL)?
        orderBook.getBestBidLevel() : orderBook.getBestAskLevel();

        if(bestLevel == nullptr) {
            break;
        }

        if(!canMatch(incoming, *bestLevel)) {
            break;
        }

        auto allocations = strategy_->allocate(incoming, *bestLevel);
        Quantity executedQuantity = 0;
        for (const auto& allocation : allocations) {
            orderBook.applyFill(allocation.orderId, allocation.quantity);
            result.push_back(Trade{
                .makerId = allocation.orderId,
                .takerId = incoming.id,
                .price = incoming.price,
                .quantity = allocation.quantity
            });
            executedQuantity += allocation.quantity;
        }
        incoming.quantity -= executedQuantity;

        if(executedQuantity == 0) {
            break;
        }
    }
    if(incoming.quantity > 0) {
        orderBook.addOrder(incoming);
    }
    return result;
}

bool MatchingEngine::canMatch(const Order& incoming, const PriceLevel& opposite) {
    if(incoming.side == Side::BUY) {
        return incoming.price >= opposite.price;
    }
    return incoming.price <= opposite.price;
}