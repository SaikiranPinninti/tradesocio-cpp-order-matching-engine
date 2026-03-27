#include "concurrent_engine.hpp"
#include "matching_engine.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#define ASSERT_TRUE(x) do { \
    if (!(x)) { \
        std::cerr << "ASSERT_TRUE failed at line " << _LINE_ << ": " #x "\n"; \
        std::exit(1); \
    } \
} while (0)

#define ASSERT_FALSE(x) ASSERT_TRUE(!(x))

#define ASSERT_EQ(a, b) do { \
    auto _a = (a); \
    auto _b = (b); \
    if (!(_a == _b)) { \
        std::cerr << "ASSERT_EQ failed at line " << _LINE_ \
                  << ": " #a " != " #b \
                  << " (" << _a << " vs " << _b << ")\n"; \
        std::exit(1); \
    } \
} while (0)

void test_price_time_priority() {
    MatchingEngine engine;
    engine.newOrder("s1", Side::SELL, 100, 5);
    engine.newOrder("s2", Side::SELL, 100, 5);

    auto trades = engine.newOrder("b1", Side::BUY, 100, 7);

    ASSERT_EQ(trades.size(), 2u);
    ASSERT_EQ(trades[0].sellOrderId, std::string("s1"));
    ASSERT_EQ(trades[0].quantity, 5);
    ASSERT_EQ(trades[1].sellOrderId, std::string("s2"));
    ASSERT_EQ(trades[1].quantity, 2);
}

void test_partial_fill() {
    MatchingEngine engine;
    engine.newOrder("b1", Side::BUY, 101, 10);
    auto trades = engine.newOrder("s1", Side::SELL, 100, 4);

    ASSERT_EQ(trades.size(), 1u);
    ASSERT_EQ(trades[0].buyOrderId, std::string("b1"));
    ASSERT_EQ(trades[0].sellOrderId, std::string("s1"));
    ASSERT_EQ(trades[0].quantity, 4);

    auto remaining = engine.getOrder("b1");
    ASSERT_TRUE(remaining.has_value());
    ASSERT_EQ(remaining->quantity, 6);
}

void test_cancel_and_modify() {
    MatchingEngine engine;
    engine.newOrder("b1", Side::BUY, 100, 10);

    ASSERT_TRUE(engine.cancelOrder("b1"));
    ASSERT_FALSE(engine.cancelOrder("b1"));

    engine.newOrder("b2", Side::BUY, 100, 10);
    auto trades = engine.modifyOrder("b2", 105, 8);
    ASSERT_EQ(trades.size(), 0u);

    auto order = engine.getOrder("b2");
    ASSERT_TRUE(order.has_value());
    ASSERT_EQ(order->price, 105);
    ASSERT_EQ(order->quantity, 8);
}

void test_modify_triggers_match() {
    MatchingEngine engine;
    engine.newOrder("s1", Side::SELL, 100, 5);
    engine.newOrder("b1", Side::BUY, 95, 5);

    auto trades = engine.modifyOrder("b1", 100, 5);
    ASSERT_EQ(trades.size(), 1u);
    ASSERT_FALSE(engine.hasOrder("b1"));
    ASSERT_FALSE(engine.hasOrder("s1"));
}

void test_best_price_priority() {
    MatchingEngine engine;
    engine.newOrder("s1", Side::SELL, 101, 5);
    engine.newOrder("s2", Side::SELL, 100, 5);

    auto trades = engine.newOrder("b1", Side::BUY, 105, 5);

    ASSERT_EQ(trades.size(), 1u);
    ASSERT_EQ(trades[0].sellOrderId, std::string("s2"));
    ASSERT_EQ(trades[0].price, 100);
}

void test_concurrent_submission() {
    ConcurrentMatchingEngine engine;

    std::vector<std::thread> producers;
    std::vector<std::string> outputs(6);

    producers.emplace_back([&] { outputs[0] = engine.submit("NEW b1 BUY 100 10"); });
    producers.emplace_back([&] { outputs[1] = engine.submit("NEW b2 BUY 101 5"); });
    producers.emplace_back([&] { outputs[2] = engine.submit("NEW s1 SELL 102 7"); });
    producers.emplace_back([&] { outputs[3] = engine.submit("NEW s2 SELL 100 8"); });
    producers.emplace_back([&] { outputs[4] = engine.submit("MODIFY s1 101 7"); });
    producers.emplace_back([&] { outputs[5] = engine.submit("PRINT"); });

    for (auto& t : producers) {
        t.join();
    }

    std::string snapshot = engine.submit("PRINT");

    ASSERT_TRUE(snapshot.find("BUY:") != std::string::npos);
    ASSERT_TRUE(snapshot.find("SELL:") != std::string::npos);

    engine.stop();
}

int main() {
    test_price_time_priority();
    test_partial_fill();
    test_cancel_and_modify();
    test_modify_triggers_match();
    test_best_price_priority();
    test_concurrent_submission();

    std::cout << "All tests passed.\n";
    return 0;
}