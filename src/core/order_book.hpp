#pragma once

#include <functional>
#include <list>
#include <map>
#include <optional>
#include <vector>

#include "core/order.hpp"
#include "core/trade.hpp"
#include "core/types.hpp"

namespace exchange {
class OrderBook {
public:
	std::vector<Trade> add(Order order);

	[[nodiscard]] std::optional<Price> best_bid() const;
	[[nodiscard]] std::optional<Price> best_ask() const;

	[[nodiscard]] Quantity quantity_at(Side side, Price price) const;
	[[nodiscard]] std::vector<Order> orders_at(Side side, Price price) const;

private:
	using Level = std::list<Order>;

	[[nodiscard]] const Level* find_level(Side side, Price price) const;

	std::map<Price, Level, std::greater<>> bids_;
	std::map<Price, Level> asks_;
};
}  // namespace exchange
