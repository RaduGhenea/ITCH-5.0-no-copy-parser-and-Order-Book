#pragma once
#include "Order.hpp"

struct Trade {
    OrderId makerId, takerId;
    Price price;
    Quantity quantity;
    bool operator==(const Trade&) const = default;
};