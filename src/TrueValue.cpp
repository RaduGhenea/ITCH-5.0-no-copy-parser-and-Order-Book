#include "TrueValue.hpp"

Price TrueValue::value() const {
    return _value;
}

void TrueValue::step(std::mt19937_64& rng) {
    _value += static_cast<Price>(rng() % (maxMove*2)) - maxMove;
}