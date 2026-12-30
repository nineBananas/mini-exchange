#pragma once

#include <ostream>

#include "core/types.hpp"

namespace exchange {
struct Trade {
	OrderId resting_id;
	OrderId incoming_id;
	Price price;
	Quantity quantity;

	friend bool operator==(const Trade&, const Trade&) = default;
};

inline std::ostream& operator<<(std::ostream& out, const Trade& trade) {
	return out << trade.quantity << " @ " << trade.price << " (resting " << trade.resting_id
	           << ", incoming " << trade.incoming_id << ')';
}
}  // namespace exchange
