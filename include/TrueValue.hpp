#pragma once
#include "Order.hpp"
#include <random>

class TrueValue {
    private:
    Price _value;
    Price maxMove;

    public:
    TrueValue(Price v, Price m) : _value(v), maxMove(m) {};
    Price value() const;
    void step(std::mt19937_64& rng);
};
