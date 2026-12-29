#pragma once

#include "core/types.hpp"

namespace exchange {
struct Order {
	OrderId id;
	Price price;
	Quantity quantity;
	Side side;
};
}  // namespace exchange
