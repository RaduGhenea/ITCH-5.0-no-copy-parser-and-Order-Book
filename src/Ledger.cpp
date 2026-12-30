#include "Ledger.hpp"


void Ledger::addTrader(TraderId trader) {
    traderAccount[trader];
}

OrderId Ledger::newOrderId(TraderId trader) {
    orderToTrader[nextOrder] = trader;
    traderAccount.at(trader);
    return nextOrder++;
}

void Ledger::record(const std::vector<Trade>& trades) {
    for(const auto& t : trades) {
        const TraderId taker = orderToTrader.at(t.takerId);
        const TraderId maker = orderToTrader.at(t.makerId);
        const auto qty = static_cast<std::int64_t>(t.quantity);
        if(t.takerSide == Side::BUY) {
            traderAccount[taker].cash -= t.price * qty;
            traderAccount[taker].inventory += qty;

            traderAccount[maker].cash += t.price * qty;
            traderAccount[maker].inventory -= qty;
        }
        else {
            traderAccount[maker].cash -= t.price * qty;
            traderAccount[maker].inventory += qty;

            traderAccount[taker].cash += t.price * qty;
            traderAccount[taker].inventory -= qty;
        }
    }
}

int64_t Ledger::pnl(TraderId trader, int64_t trueValue) const {
    const auto& [cash, inventory] = traderAccount.at(trader);
    return cash + inventory * trueValue;
}

const Account* Ledger::getAccountById(TraderId id) const {
    auto it = traderAccount.find(id);
    if(it == traderAccount.end()) {
        return nullptr;
    }
    return &it->second;
}