#pragma once
#include "Order.hpp"

inline Order makeBuy(OrderId id, Price price, Quantity qty) {
    return Order{
        .id = id,
        .side = Side::BUY,
        .price = price,
        .quantity = qty
    };
}

inline Order makeSell(OrderId id, Price price, Quantity qty) {
    return Order{
        .id = id,
        .side = Side::SELL,
        .price = price,
        .quantity = qty
    };
}