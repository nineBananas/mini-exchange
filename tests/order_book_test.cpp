#include "core/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <vector>

#include "core/types.hpp"

namespace {
using exchange::Order;
using exchange::OrderBook;
using exchange::OrderId;
using exchange::Price;
using exchange::Quantity;
using exchange::Side;

Order buy(OrderId id, Quantity quantity, Price price) {
	return {.id = id, .price = price, .quantity = quantity, .side = Side::Buy};
}

Order sell(OrderId id, Quantity quantity, Price price) {
	return {.id = id, .price = price, .quantity = quantity, .side = Side::Sell};
}

std::vector<OrderId> ids_at(const OrderBook& book, Side side, Price price) {
	std::vector<OrderId> ids;
	for (const auto& order : book.orders_at(side, price)) {
		ids.push_back(order.id);
	}
	return ids;
}

TEST(OrderBook, StartsEmpty) {
	const OrderBook book;
	EXPECT_EQ(book.best_ask(), std::nullopt);
	EXPECT_EQ(book.best_bid(), std::nullopt);
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{0});
	EXPECT_TRUE(book.orders_at(Side::Buy, Price{0}).empty());
}

TEST(OrderBook, BestBidIsTheHighest) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10047}));
	book.add(buy(OrderId{2}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{3}, Quantity{100}, Price{10048}));
	EXPECT_EQ(book.best_bid(), Price{10049});
	EXPECT_EQ(book.best_ask(), std::nullopt);
}

TEST(OrderBook, BestAskIsLowest) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10052}));
	book.add(sell(OrderId{2}, Quantity{200}, Price{10051}));
	book.add(sell(OrderId{3}, Quantity{300}, Price{10053}));
	EXPECT_EQ(book.best_ask(), Price{10051});
	EXPECT_EQ(book.best_bid(), std::nullopt);
}

TEST(OrderBook, KeepsArrivalOrderAtOnePrice) {
	OrderBook book;

	book.add(buy(OrderId{7}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{3}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{5}, Quantity{100}, Price{10049}));

	const std::vector<OrderId> expected{OrderId{7}, OrderId{3}, OrderId{5}};
	EXPECT_EQ(ids_at(book, Side::Buy, Price{10049}), expected);
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{300});

	book.add(sell(OrderId{9}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{8}, Quantity{100}, Price{10051}));

	const std::vector<OrderId> expected_sells{OrderId{9}, OrderId{8}};
	EXPECT_EQ(ids_at(book, Side::Sell, Price{10051}), expected_sells);
}

TEST(OrderBook, KeepsSidesAndLevelsApart) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{200}, Price{10049}));
	book.add(buy(OrderId{3}, Quantity{500}, Price{10048}));
	book.add(sell(OrderId{4}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{5}, Quantity{200}, Price{10052}));

	EXPECT_EQ(book.best_bid(), Price{10049});
	EXPECT_EQ(book.best_ask(), Price{10051});
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{300});
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10048}), Quantity{500});
	EXPECT_EQ(book.quantity_at(Side::Sell, Price{10051}), Quantity{100});
	EXPECT_EQ(book.quantity_at(Side::Sell, Price{10052}), Quantity{200});

	EXPECT_EQ(book.quantity_at(Side::Sell, Price{10049}), Quantity{0});
}
}  // namespace
