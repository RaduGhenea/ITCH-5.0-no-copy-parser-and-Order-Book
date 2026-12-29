#include "MatchingEngine.hpp"
#include <memory>
#include <stdexcept>

namespace {
    void validate(Price price, Quantity qty) {
        if(qty == 0) {
            throw std::invalid_argument("Order quantity cannot be 0");
        }
        if(price <= 0) {
            throw std::invalid_argument("Order price cannot be negative");
        }
    }
}

MatchingEngine::MatchingEngine(
    LimitOrderBook& book,
    std::unique_ptr<MatchingStrategy> strategy
) : orderBook(book), strategy_(std::move(strategy)), counter(0u) {}

std::vector<Trade> MatchingEngine::processOrder(Order incoming) {
    validate(incoming.price, incoming.quantity);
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
        const Price levelPrice = bestLevel->price;
        for (const auto& allocation : allocations) {
            orderBook.applyFill(allocation.orderId, allocation.quantity);
            result.push_back(Trade{
                .makerId = allocation.orderId,
                .takerId = incoming.id,
                .takerSide = incoming.side,
                .price = levelPrice,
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

std::optional<std::vector<Trade>> MatchingEngine::modifyOrder(OrderId id, Price price, Quantity qty) {
    const Order* existing = orderBook.getOrderById(id);
    if(existing == nullptr) {
        return std::nullopt;
    }
    if(qty == 0) {
        orderBook.cancelOrder(id);
        return std::vector<Trade>{};
    }
    validate(price, qty);
    Order modifiedOrder = *existing;
    if(modifiedOrder.price != price || qty > modifiedOrder.quantity) {
        orderBook.cancelOrder(id);
        modifiedOrder.price = price;
        modifiedOrder.quantity = qty;
        return processOrder(modifiedOrder);
    }

    orderBook.reduceOrder(id, qty);
    return std::vector<Trade>{};
}

bool MatchingEngine::canMatch(const Order& incoming, const PriceLevel& opposite) {
    if(incoming.side == Side::BUY) {
        return incoming.price >= opposite.price;
    }
    return incoming.price <= opposite.price;
}