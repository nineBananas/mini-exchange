#pragma once

#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include "core/order.hpp"
#include "core/trade.hpp"
#include "core/types.hpp"

namespace exchange {
class OrderBook {
public:
	OrderBook() = default;

	OrderBook(const OrderBook&) = delete;
	OrderBook& operator=(const OrderBook&) = delete;

	std::vector<Trade> add(Order order, OrderType type = OrderType::Limit);

	[[nodiscard]] bool cancel(OrderId id);

	[[nodiscard]] std::optional<std::vector<Trade>> modify(OrderId id, Price price,
	                                                       Quantity quantity);

	[[nodiscard]] std::optional<Price> best_bid() const;
	[[nodiscard]] std::optional<Price> best_ask() const;

	[[nodiscard]] Quantity quantity_at(Side side, Price price) const;
	[[nodiscard]] std::vector<Order> orders_at(Side side, Price price) const;

private:
	using Level = std::list<Order>;

	[[nodiscard]] const Level* find_level(Side side, Price price) const;

	template <typename Levels>
	void match(Order& incoming, Levels& levels, std::vector<Trade>& trades);

	template <typename Levels>
	void rest(const Order& order, Levels& levels);

	template <typename Levels>
	void remove(Level::iterator order, Levels& levels);

	std::map<Price, Level, std::greater<>> bids_;
	std::map<Price, Level> asks_;

	std::unordered_map<OrderId, Level::iterator> orders_by_id_;
};
}  // namespace exchange
