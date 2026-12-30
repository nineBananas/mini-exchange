#include "core/order_book.hpp"

#include <algorithm>
#include <cassert>

#include "core/types.hpp"

namespace exchange {
namespace {
bool accepts(const Order& order, Price price) {
	return order.side == Side::Buy ? price <= order.price : price >= order.price;
}

template <typename Levels>
void match(Order& incoming, Levels& levels, std::vector<Trade>& trades) {
	while (incoming.quantity > Quantity{0} && !levels.empty()) {
		const auto best = levels.begin();
		auto& [price, queue] = *best;
		if (!accepts(incoming, price)) {
			break;
		}

		Order& resting = queue.front();
		const Quantity traded = std::min(incoming.quantity, resting.quantity);
		trades.push_back({
			.resting_id = resting.id,
			.incoming_id = incoming.id,
			.price = price,
			.quantity = traded,
		});
		incoming.quantity -= traded;
		resting.quantity -= traded;

		if (resting.quantity == Quantity{0}) {
			queue.pop_front();
			if (queue.empty()) {
				levels.erase(best);
			}
		}
	}
}
}  // namespace

std::vector<Trade> OrderBook::add(Order order) {
	assert(order.quantity > Quantity{0});

	std::vector<Trade> trades;
	if (order.side == Side::Buy) {
		match(order, asks_, trades);
		if (order.quantity > Quantity{0}) {
			bids_[order.price].push_back(order);
		}
	} else {
		match(order, bids_, trades);
		if (order.quantity > Quantity{0}) {
			asks_[order.price].push_back(order);
		}
	}

	assert(bids_.empty() || asks_.empty() || *best_ask() > *best_bid());
	return trades;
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
