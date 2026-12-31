#include "core/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <type_traits>
#include <vector>

#include "core/types.hpp"

namespace {
using exchange::Order;
using exchange::OrderBook;
using exchange::OrderId;
using exchange::OrderType;
using exchange::Price;
using exchange::Quantity;
using exchange::Side;
using exchange::Trade;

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

TEST(Matching, NoTradeWhenPricesDoNotMeet) {
	OrderBook book;
	EXPECT_TRUE(book.add(sell(OrderId{1}, Quantity{100}, Price{10051})).empty());
	EXPECT_TRUE(book.add(buy(OrderId{2}, Quantity{100}, Price{10050})).empty());
	EXPECT_EQ(book.best_bid(), Price{10050});
	EXPECT_EQ(book.best_ask(), Price{10051});
}

TEST(Matching, EqualOrdersFillEachOther) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	const auto trades = book.add(buy(OrderId{2}, Quantity{100}, Price{10051}));

	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{2}, Price{10051}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);

	EXPECT_EQ(book.best_bid(), std::nullopt);
	EXPECT_EQ(book.best_ask(), std::nullopt);
}

TEST(Matching, TradesAtTheRestingPrice) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	const auto trades = book.add(buy(OrderId{2}, Quantity{100}, Price{10060}));

	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{2}, Price{10051}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);
}

TEST(Matching, PartlyFilledRestingOrderKeepsItsPlace) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{200}, Price{10049}));
	book.add(sell(OrderId{3}, Quantity{30}, Price{10049}));

	const std::vector<OrderId> expected_queue{OrderId{1}, OrderId{2}};
	EXPECT_EQ(ids_at(book, Side::Buy, Price{10049}), expected_queue);
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{270});

	const auto trades = book.add(sell(OrderId{4}, Quantity{100}, Price{10049}));
	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{4}, Price{10049}, Quantity{70}},
		{OrderId{2}, OrderId{4}, Price{10049}, Quantity{30}},
	};
	EXPECT_EQ(trades, expected);
}

TEST(Matching, SellWalksDownThroughLevels) {
	OrderBook book;
	book.add(buy(OrderId{3}, Quantity{500}, Price{10048}));
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{200}, Price{10049}));

	const auto trades = book.add(sell(OrderId{4}, Quantity{400}, Price{10048}));
	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{4}, Price{10049}, Quantity{100}},
		{OrderId{2}, OrderId{4}, Price{10049}, Quantity{200}},
		{OrderId{3}, OrderId{4}, Price{10048}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);
	EXPECT_EQ(book.best_bid(), Price{10048});
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10048}), Quantity{400});
	EXPECT_EQ(book.best_ask(), std::nullopt);
}

TEST(Matching, BuyStopsAtItsLimitAndRestsTheRemainder) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{2}, Quantity{100}, Price{10052}));
	book.add(sell(OrderId{3}, Quantity{100}, Price{10053}));

	const auto trades = book.add(buy(OrderId{4}, Quantity{250}, Price{10052}));
	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{4}, Price{10051}, Quantity{100}},
		{OrderId{2}, OrderId{4}, Price{10052}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);

	EXPECT_EQ(book.best_bid(), Price{10052});
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10052}), Quantity{50});
	EXPECT_EQ(book.best_ask(), Price{10053});
	EXPECT_EQ(book.quantity_at(Side::Sell, Price{10053}), Quantity{100});
}

static_assert(!std::is_copy_constructible_v<OrderBook>);
static_assert(!std::is_copy_assignable_v<OrderBook>);

TEST(Cancel, RemovesOnlyTheGivenOrder) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{200}, Price{10049}));
	book.add(buy(OrderId{3}, Quantity{300}, Price{10049}));

	EXPECT_TRUE(book.cancel(OrderId{2}));  // from the middle of the queue

	const std::vector<OrderId> expected{OrderId{1}, OrderId{3}};
	EXPECT_EQ(ids_at(book, Side::Buy, Price{10049}), expected);
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{400});
}

TEST(Cancel, UnknownOrderIsRefused) {
	OrderBook book;
	EXPECT_FALSE(book.cancel(OrderId{1}));

	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	EXPECT_FALSE(book.cancel(OrderId{2}));
	EXPECT_TRUE(book.cancel(OrderId{1}));
	EXPECT_FALSE(book.cancel(OrderId{1}));  // already gone
}

TEST(Cancel, EmptiedLevelDisappears) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{100}, Price{10048}));
	book.add(sell(OrderId{3}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{4}, Quantity{100}, Price{10052}));

	EXPECT_TRUE(book.cancel(OrderId{1}));
	EXPECT_EQ(book.best_bid(), Price{10048});

	EXPECT_TRUE(book.cancel(OrderId{3}));
	EXPECT_EQ(book.best_ask(), Price{10052});
}

TEST(Cancel, CancelledOrderDoesNotTrade) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{2}, Quantity{100}, Price{10051}));
	EXPECT_TRUE(book.cancel(OrderId{1}));

	const auto trades = book.add(buy(OrderId{3}, Quantity{100}, Price{10051}));
	const std::vector<Trade> expected{
		{OrderId{2}, OrderId{3}, Price{10051}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);
}

TEST(Cancel, FilledOrdersCannotBeCancelled) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(buy(OrderId{2}, Quantity{100}, Price{10051}));

	EXPECT_FALSE(book.cancel(OrderId{1}));  // was waiting, then filled
	EXPECT_FALSE(book.cancel(OrderId{2}));  // filled on arrival, never waited
}

TEST(Cancel, PartlyFilledOrderCanBeCancelled) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(buy(OrderId{2}, Quantity{30}, Price{10051}));

	EXPECT_TRUE(book.cancel(OrderId{1}));  // cancels the remaining 70
	EXPECT_EQ(book.best_ask(), std::nullopt);
}

const std::vector<Trade> no_trades{};

TEST(Modify, KeepsPlaceIfQuantityDoesNotGrow) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{200}, Price{10049}));
	const std::vector<OrderId> expected{OrderId{1}, OrderId{2}};

	EXPECT_EQ(book.modify(OrderId{1}, Price{10049}, Quantity{60}), no_trades);
	EXPECT_EQ(ids_at(book, Side::Buy, Price{10049}), expected);
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{260});

	// Asking for the values it already has changes nothing.
	EXPECT_EQ(book.modify(OrderId{1}, Price{10049}, Quantity{60}), no_trades);
	EXPECT_EQ(ids_at(book, Side::Buy, Price{10049}), expected);
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{260});
}

TEST(Modify, LosesPlaceIfQuantityGrows) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{200}, Price{10049}));

	EXPECT_EQ(book.modify(OrderId{1}, Price{10049}, Quantity{101}), no_trades);

	const std::vector<OrderId> expected{OrderId{2}, OrderId{1}};
	EXPECT_EQ(ids_at(book, Side::Buy, Price{10049}), expected);
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10049}), Quantity{301});
}

TEST(Modify, NewPriceMeansBackOfTheNewQueue) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{100}, Price{10048}));

	// A smaller quantity does not help: the price changed.
	EXPECT_EQ(book.modify(OrderId{1}, Price{10048}, Quantity{50}), no_trades);

	const std::vector<OrderId> expected{OrderId{2}, OrderId{1}};
	EXPECT_EQ(ids_at(book, Side::Buy, Price{10048}), expected);
	EXPECT_EQ(book.best_bid(), Price{10048});  // the old level is gone
}

TEST(Modify, NewPriceCanTradeAtOnce) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(buy(OrderId{2}, Quantity{150}, Price{10049}));

	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{2}, Price{10051}, Quantity{100}},
	};
	EXPECT_EQ(book.modify(OrderId{2}, Price{10052}, Quantity{150}), expected);

	// The other 50 wait at the new price.
	EXPECT_EQ(book.best_bid(), Price{10052});
	EXPECT_EQ(book.quantity_at(Side::Buy, Price{10052}), Quantity{50});
	EXPECT_EQ(book.best_ask(), std::nullopt);
}

TEST(Modify, UnknownOrderIsRefused) {
	OrderBook book;
	EXPECT_EQ(book.modify(OrderId{1}, Price{10049}, Quantity{100}), std::nullopt);
	EXPECT_EQ(book.best_bid(), std::nullopt);  // and it was not added by accident
}

TEST(Modify, ModifiedOrderCanStillBeCancelled) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	EXPECT_EQ(book.modify(OrderId{1}, Price{10053}, Quantity{100}), no_trades);
	EXPECT_EQ(book.best_ask(), Price{10053});

	EXPECT_TRUE(book.cancel(OrderId{1}));
	EXPECT_EQ(book.best_ask(), std::nullopt);
	EXPECT_FALSE(book.cancel(OrderId{1}));
}

TEST(OrderTypes, MarketBuyTakesAnyPrice) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{2}, Quantity{100}, Price{99999}));

	const auto trades = book.add(buy(OrderId{3}, Quantity{150}, Price{0}), OrderType::Market);
	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{3}, Price{10051}, Quantity{100}},
		{OrderId{2}, OrderId{3}, Price{99999}, Quantity{50}},
	};
	EXPECT_EQ(trades, expected);
	EXPECT_EQ(book.quantity_at(Side::Sell, Price{99999}), Quantity{50});
}

TEST(OrderTypes, MarketSellTakesNegativePricesAndNeverRests) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{-5}));

	const auto trades = book.add(sell(OrderId{2}, Quantity{150}, Price{0}), OrderType::Market);
	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{2}, Price{-5}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);

	EXPECT_EQ(book.best_ask(), std::nullopt);
	EXPECT_FALSE(book.cancel(OrderId{2}));
}

TEST(OrderTypes, MarketOnEmptyBookDoesNothing) {
	OrderBook book;
	EXPECT_EQ(book.add(buy(OrderId{1}, Quantity{100}, Price{0}), OrderType::Market), no_trades);
	EXPECT_EQ(book.best_bid(), std::nullopt);
}

TEST(OrderTypes, ImmediateOrCancelRespectsItsLimitAndNeverRests) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{2}, Quantity{100}, Price{10052}));

	const auto trades =
		book.add(buy(OrderId{3}, Quantity{150}, Price{10051}), OrderType::ImmediateOrCancel);
	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{3}, Price{10051}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);
	EXPECT_EQ(book.best_ask(), Price{10052});
	EXPECT_EQ(book.best_bid(), std::nullopt);
}

TEST(OrderTypes, FillOrKillTradesEverythingIfItCan) {
	OrderBook book;
	book.add(buy(OrderId{1}, Quantity{100}, Price{10049}));
	book.add(buy(OrderId{2}, Quantity{100}, Price{10048}));

	const auto trades =
		book.add(sell(OrderId{3}, Quantity{200}, Price{10048}), OrderType::FillOrKill);
	const std::vector<Trade> expected{
		{OrderId{1}, OrderId{3}, Price{10049}, Quantity{100}},
		{OrderId{2}, OrderId{3}, Price{10048}, Quantity{100}},
	};
	EXPECT_EQ(trades, expected);
	EXPECT_EQ(book.best_bid(), std::nullopt);
}

TEST(OrderTypes, FillOrKillDoesNothingIfItCannot) {
	OrderBook book;
	book.add(sell(OrderId{1}, Quantity{100}, Price{10051}));
	book.add(sell(OrderId{2}, Quantity{100}, Price{10052}));

	EXPECT_EQ(book.add(buy(OrderId{3}, Quantity{201}, Price{10052}), OrderType::FillOrKill),
	          no_trades);
	EXPECT_EQ(book.add(buy(OrderId{4}, Quantity{101}, Price{10051}), OrderType::FillOrKill),
	          no_trades);

	EXPECT_EQ(book.quantity_at(Side::Sell, Price{10051}), Quantity{100});
	EXPECT_EQ(book.quantity_at(Side::Sell, Price{10052}), Quantity{100});
	EXPECT_EQ(book.best_bid(), std::nullopt);
}
}  // namespace
