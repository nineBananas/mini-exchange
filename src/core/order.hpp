#pragma once

#include "core/types.hpp"

namespace exchange {
enum class OrderType : std::uint8_t {
	Limit,
	Market,
	ImmediateOrCancel,
	FillOrKill,
};

struct Order {
	OrderId id;
	Price price;
	Quantity quantity;
	Side side;
};
}  // namespace exchange
