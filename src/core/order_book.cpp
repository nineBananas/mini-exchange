#include "core/order_book.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>

#include "core/types.hpp"

namespace exchange {
namespace {
bool accepts(const Order& order, Price price) {
	return order.side == Side::Buy ? price <= order.price : price >= order.price;
}

Price unlimited_price(Side side) {
	using Limit = std::numeric_limits<std::int64_t>;
	return Price{side == Side::Sell ? Limit::min() : Limit::max()};
}

template <typename Levels>
bool can_fill(const Order& incoming, const Levels& levels) {
	Quantity missing = incoming.quantity;
	for (const auto& [price, queue] : levels) {
		if (!accepts(incoming, price)) {
			return false;
		}
		for (const Order& resting : queue) {
			if (resting.quantity >= missing) {
				return true;
			}
			missing -= resting.quantity;
		}
	}
	return false;
}
}  // namespace

std::vector<Trade> OrderBook::add(Order order, OrderType type) {
	assert(order.quantity > Quantity{0});
	assert(!orders_by_id_.contains(order.id));

	if (type == OrderType::Market) {
		order.price = unlimited_price(order.side);
	} else if (type == OrderType::FillOrKill) {
		const bool fillable = order.side == Side::Buy ? can_fill(order, asks_) : can_fill(order, bids_);
		if (!fillable) {
			return {};
		}
	}

	std::vector<Trade> trades;
	if (order.side == Side::Buy) {
		match(order, asks_, trades);
	} else {
		match(order, bids_, trades);
	}

	if (type == OrderType::Limit && order.quantity > Quantity{0}) {
		if (order.side == Side::Buy) {
			rest(order, bids_);
		} else {
			rest(order, asks_);
		}
	}

	assert(type != OrderType::FillOrKill || order.quantity == Quantity{0});
	assert(bids_.empty() || asks_.empty() || *best_ask() > *best_bid());
	return trades;
}

bool OrderBook::cancel(OrderId id) {
	const auto entry = orders_by_id_.find(id);
	if (entry == orders_by_id_.end()) {
		return false;
	}

	const Level::iterator order = entry->second;
	orders_by_id_.erase(entry);

	if (order->side == Side::Buy) {
		remove(order, bids_);
	} else {
		remove(order, asks_);
	}
	return true;
}

std::optional<std::vector<Trade>> OrderBook::modify(OrderId id, Price price, Quantity quantity) {
	assert(quantity > Quantity{0});

	const auto entry = orders_by_id_.find(id);
	if (entry == orders_by_id_.end()) {
		return std::nullopt;
	}

	Order& order = *entry->second;
	if (price == order.price && quantity <= order.quantity) {
		order.quantity = quantity;
		return std::vector<Trade>{};
	}

	const Order replacement{.id = id, .price = price, .quantity = quantity, .side = order.side};

	[[maybe_unused]] const bool cancelled = cancel(id);
	assert(cancelled);

	return add(replacement);
}

template <typename Levels>
void OrderBook::match(Order& incoming, Levels& levels, std::vector<Trade>& trades) {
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
			orders_by_id_.erase(resting.id);
			queue.pop_front();
			if (queue.empty()) {
				levels.erase(best);
			}
		}
	}
}

template <typename Levels>
void OrderBook::rest(const Order& order, Levels& levels) {
	Level& queue = levels[order.price];
	const auto position = queue.insert(queue.end(), order);
	orders_by_id_.emplace(order.id, position);
}

template <typename Levels>
void OrderBook::remove(Level::iterator order, Levels& levels) {
	const auto level = levels.find(order->price);
	assert(level != levels.end());

	level->second.erase(order);
	if (level->second.empty()) {
		levels.erase(level);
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
