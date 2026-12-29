#include "core/order_book.hpp"

#include <cassert>

#include "core/types.hpp"

namespace exchange {
void OrderBook::add(const Order& order) {
	assert(order.quantity > Quantity{0});

	if (order.side == Side::Buy) {
		assert(asks_.empty() || asks_.begin()->first > order.price);
		bids_[order.price].push_back(order);
	} else {
		assert(bids_.empty() || bids_.begin()->first < order.price);
		asks_[order.price].push_back(order);
	}
}

std::optional<Price> OrderBook::best_bid() const {
	if (bids_.empty()) {
		return std::nullopt;
	}
	return bids_.begin()->first;
}

std::optional<Price> OrderBook::best_ask() const {
	if (asks_.empty()) {
		return std::nullopt;
	}
	return asks_.begin()->first;
}

Quantity OrderBook::quantity_at(Side side, Price price) const {
	Quantity total{0};
	if (const auto* level = find_level(side, price)) {
		for (const auto& order : *level) {
			total += order.quantity;
		}
	}
	return total;
}

std::vector<Order> OrderBook::orders_at(Side side, Price price) const {
	const Level* level = find_level(side, price);
	if (level == nullptr) {
		return {};
	}
	return std::vector<Order>(level->begin(), level->end());
}

const OrderBook::Level* OrderBook::find_level(Side side, Price price) const {
	if (side == Side::Buy) {
		const auto it = bids_.find(price);
		return it == bids_.end() ? nullptr : &it->second;
	}
	const auto it = asks_.find(price);
	return it == asks_.end() ? nullptr : &it->second;
}
}  // namespace exchange
