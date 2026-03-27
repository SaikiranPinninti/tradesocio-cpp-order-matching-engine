#pragma once

#include <cstdint>
#include <string>
#include <utility>

enum class Side {
    BUY,
    SELL
};

inline std::string sideToString(Side side) {
    return side == Side::BUY ? "BUY" : "SELL";
}

struct Order {
    std::string id;
    Side side{};
    int price{};
    int quantity{};
    std::uint64_t timestamp{};

    Order() = default;

    Order(std::string orderId, Side s, int p, int q, std::uint64_t ts)
        : id(std::move(orderId)), side(s), price(p), quantity(q), timestamp(ts) {}
};

struct Trade {
    std::string buyOrderId;
    std::string sellOrderId;
    int price{};
    int quantity{};
};