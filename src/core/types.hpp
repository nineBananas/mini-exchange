#pragma once

#include <cassert>
#include <compare>
#include <cstdint>
#include <ostream>

namespace exchange {

enum class Side : std::uint8_t { Buy, Sell };

inline std::ostream& operator<<(std::ostream& out, Side side) {
	return out << (side == Side::Buy ? "Buy" : "Sell");
}

template <typename Tag, typename Rep>
class StrongType {
public:
	constexpr explicit StrongType(Rep value) noexcept : value_{value} {}
	[[nodiscard]] constexpr Rep value() const noexcept {
		return value_;
	}
	friend constexpr auto operator<=>(const StrongType&, const StrongType&) noexcept = default;
	friend std::ostream& operator<<(std::ostream& out, const StrongType strong) {
		return out << strong.value_;
	}

private:
	Rep value_;
};

using Price = StrongType<struct PriceTag, std::int64_t>;
using Quantity = StrongType<struct QuantityTag, std::uint64_t>;
using OrderId = StrongType<struct OrderIdTag, std::uint64_t>;

constexpr Quantity operator+(Quantity a, Quantity b) noexcept {
	return Quantity{a.value() + b.value()};
}

constexpr Quantity operator-(Quantity a, Quantity b) noexcept {
	assert(a >= b);
	return Quantity{a.value() - b.value()};
}

constexpr Quantity& operator+=(Quantity& a, Quantity b) noexcept {
	return a = a + b;
}

constexpr Quantity& operator-=(Quantity& a, Quantity b) noexcept {
	return a = a - b;
}
}  // namespace exchange
