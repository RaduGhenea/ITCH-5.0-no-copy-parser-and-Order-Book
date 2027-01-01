#include "LimitOrderBook.hpp"
#include "Ledger.hpp"
#include <random>
using Rng = std::mt19937_64;

struct MarketView {
    const LimitOrderBook& book;
    const Account& account;
};

struct OrderRequest { Side side; Price price; Quantity quantity; };

class Trader {
public:
    virtual ~Trader() = default;
    virtual std::vector<OrderRequest> act(const MarketView& view, Rng& rng) = 0;
};