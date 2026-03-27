#pragma once

#include "order.hpp"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class MatchingEngine {
public:
    MatchingEngine();

    std::vector<Trade> newOrder(const std::string& id, Side side, int price, int quantity);
    bool cancelOrder(const std::string& id);
    std::vector<Trade> modifyOrder(const std::string& id, int newPrice, int newQuantity);

    bool hasOrder(const std::string& id) const;
    std::optional<Order> getOrder(const std::string& id) const;

    std::string printBook() const;
    std::string executeCommand(const std::string& line);

private:
    struct Node {
        Order order;
        Node* prev = nullptr;
        Node* next = nullptr;

        explicit Node(const Order& o) : order(o) {}
    };

    struct PriceLevel {
        Node* head = nullptr;
        Node* tail = nullptr;
        int totalQuantity = 0;

        bool empty() const { return head == nullptr; }

        void append(Node* node);
        void remove(Node* node);
    };

    struct OrderRef {
        Side side;
        int price;
        Node* node;
    };

    std::map<int, PriceLevel, std::greater<int>> buyBook_;
    std::map<int, PriceLevel, std::less<int>> sellBook_;
    std::unordered_map<std::string, OrderRef> orderIndex_;
    std::vector<std::unique_ptr<Node>> storage_;
    std::uint64_t nextTimestamp_ = 1;

private:
    Node* createNode(const Order& order);
    void addToBook(Node* node);
    void removeFromBook(const std::string& id);
    void cleanupEmptyPriceLevel(Side side, int price);

    std::vector<Trade> matchIncomingBuy(Order incoming);
    std::vector<Trade> matchIncomingSell(Order incoming);

    static std::string tradesToString(const std::vector<Trade>& trades);
};