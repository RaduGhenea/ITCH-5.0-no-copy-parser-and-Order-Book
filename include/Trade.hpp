#pragma once
#include "Order.hpp"

struct Trade {
    OrderId makerId, takerId;
    Side takerSide;
    Price price;
    Quantity quantity;
    bool operator==(const Trade&) const = default;
};