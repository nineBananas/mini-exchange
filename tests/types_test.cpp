#include "core/types.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <sstream>
#include <type_traits>

namespace {
using exchange::OrderId;
using exchange::Price;
using exchange::Quantity;
using exchange::Side;

template <typename T>
concept Addable = requires(T a, T b) { a + b; };

static_assert(!std::is_constructible_v<Price, Quantity>);
static_assert(!std::is_constructible_v<Quantity, OrderId>);
static_assert(!std::is_constructible_v<OrderId, Price>);

static_assert(!std::is_convertible_v<std::int64_t, Price>);
static_assert(!std::is_convertible_v<Price, std::int64_t>);

static_assert(Addable<Quantity>);
static_assert(!Addable<Price>);
static_assert(!Addable<OrderId>);

static_assert(sizeof(Price) == sizeof(std::int64_t));
static_assert(std::is_trivially_copyable_v<Price>);

TEST(Types, PricesCompareByValue) {
	Price p{10500};
	EXPECT_EQ(p, Price{10500});
	EXPECT_NE(p, Price{10501});
	EXPECT_LT(p, Price{10501});
	EXPECT_GT(p, Price{10499});
	EXPECT_LT(Price{-1}, Price{0});
}

TEST(Types, QuantitiesAddAndSubtract) {
	Quantity remaining{100};
	remaining -= Quantity{30};
	EXPECT_EQ(remaining, Quantity{70});

	remaining += Quantity{5};
	EXPECT_EQ(remaining, Quantity{75});

	EXPECT_EQ(remaining - remaining, Quantity{0});
}

TEST(Types, PrintReadably) {
	std::ostringstream out;
	out << Side::Buy << ' ' << Quantity{100} << " @ " << Price{10050} << ", " << Side::Sell;
	EXPECT_EQ(out.str(), "Buy 100 @ 10050, Sell");
}
}  // namespace
