#include "matching_engine.hpp"

#include <algorithm>
#include <cassert>
#include <sstream>
#include <stdexcept>

void MatchingEngine::PriceLevel::append(Node* node) {
    node->prev = tail;
    node->next = nullptr;

    if (tail) {
        tail->next = node;
    } else {
        head = node;
    }

    tail = node;
    totalQuantity += node->order.quantity;
}

void MatchingEngine::PriceLevel::remove(Node* node) {
    if (node->prev) {
        node->prev->next = node->next;
    } else {
        head = node->next;
    }

    if (node->next) {
        node->next->prev = node->prev;
    } else {
        tail = node->prev;
    }

    totalQuantity -= node->order.quantity;
    node->prev = nullptr;
    node->next = nullptr;
}

MatchingEngine::MatchingEngine() = default;

MatchingEngine::Node* MatchingEngine::createNode(const Order& order) {
    storage_.push_back(std::make_unique<Node>(order));
    return storage_.back().get();
}

bool MatchingEngine::hasOrder(const std::string& id) const {
    return orderIndex_.find(id) != orderIndex_.end();
}

std::optional<Order> MatchingEngine::getOrder(const std::string& id) const {
    auto it = orderIndex_.find(id);
    if (it == orderIndex_.end()) {
        return std::nullopt;
    }
    return it->second.node->order;
}

void MatchingEngine::addToBook(Node* node) {
    if (node->order.side == Side::BUY) {
        auto& level = buyBook_[node->order.price];
        level.append(node);
    } else {
        auto& level = sellBook_[node->order.price];
        level.append(node);
    }

    orderIndex_[node->order.id] = OrderRef{node->order.side, node->order.price, node};
}

void MatchingEngine::cleanupEmptyPriceLevel(Side side, int price) {
    if (side == Side::BUY) {
        auto it = buyBook_.find(price);
        if (it != buyBook_.end() && it->second.empty()) {
            buyBook_.erase(it);
        }
    } else {
        auto it = sellBook_.find(price);
        if (it != sellBook_.end() && it->second.empty()) {
            sellBook_.erase(it);
        }
    }
}

void MatchingEngine::removeFromBook(const std::string& id) {
    auto it = orderIndex_.find(id);
    if (it == orderIndex_.end()) {
        return;
    }

    OrderRef ref = it->second;
    if (ref.side == Side::BUY) {
        auto levelIt = buyBook_.find(ref.price);
        assert(levelIt != buyBook_.end());
        levelIt->second.remove(ref.node);
        cleanupEmptyPriceLevel(ref.side, ref.price);
    } else {
        auto levelIt = sellBook_.find(ref.price);
        assert(levelIt != sellBook_.end());
        levelIt->second.remove(ref.node);
        cleanupEmptyPriceLevel(ref.side, ref.price);
    }

    orderIndex_.erase(it);
}

bool MatchingEngine::cancelOrder(const std::string& id) {
    if (!hasOrder(id)) {
        return false;
    }
    removeFromBook(id);
    return true;
}

std::vector<Trade> MatchingEngine::newOrder(const std::string& id, Side side, int price, int quantity) {
    if (id.empty()) {
        throw std::invalid_argument("Order id cannot be empty");
    }
    if (price <= 0) {
        throw std::invalid_argument("Price must be > 0");
    }
    if (quantity <= 0) {
        throw std::invalid_argument("Quantity must be > 0");
    }
    if (hasOrder(id)) {
        throw std::invalid_argument("Duplicate order id: " + id);
    }

    Order incoming{id, side, price, quantity, nextTimestamp_++};
    return side == Side::BUY ? matchIncomingBuy(incoming) : matchIncomingSell(incoming);
}

std::vector<Trade> MatchingEngine::modifyOrder(const std::string& id, int newPrice, int newQuantity) {
    if (newPrice <= 0) {
        throw std::invalid_argument("New price must be > 0");
    }
    if (newQuantity <= 0) {
        throw std::invalid_argument("New quantity must be > 0");
    }

    auto it = orderIndex_.find(id);
    if (it == orderIndex_.end()) {
        throw std::invalid_argument("Cannot modify non-existent order: " + id);
    }

    Side side = it->second.side;
    removeFromBook(id);
    return newOrder(id, side, newPrice, newQuantity);
}

std::vector<Trade> MatchingEngine::matchIncomingBuy(Order incoming) {
    std::vector<Trade> trades;

    while (incoming.quantity > 0 && !sellBook_.empty()) {
        auto bestSellIt = sellBook_.begin();
        int bestSellPrice = bestSellIt->first;
        if (incoming.price < bestSellPrice) {
            break;
        }

        auto& level = bestSellIt->second;
        Node* resting = level.head;
        int tradedQty = std::min(incoming.quantity, resting->order.quantity);
        int executionPrice = resting->order.price;

        trades.push_back(Trade{incoming.id, resting->order.id, executionPrice, tradedQty});

        incoming.quantity -= tradedQty;
        resting->order.quantity -= tradedQty;

        if (resting->order.quantity == 0) {
            level.remove(resting);
            orderIndex_.erase(resting->order.id);
        } else {
            level.totalQuantity -= tradedQty;
        }

        if (level.empty()) {
            sellBook_.erase(bestSellIt);
        }
    }

    if (incoming.quantity > 0) {
        Node* node = createNode(incoming);
        addToBook(node);
    }

    return trades;
}

std::vector<Trade> MatchingEngine::matchIncomingSell(Order incoming) {
    std::vector<Trade> trades;

    while (incoming.quantity > 0 && !buyBook_.empty()) {
        auto bestBuyIt = buyBook_.begin();
        int bestBuyPrice = bestBuyIt->first;
        if (incoming.price > bestBuyPrice) {
            break;
        }

        auto& level = bestBuyIt->second;
        Node* resting = level.head;
        int tradedQty = std::min(incoming.quantity, resting->order.quantity);
        int executionPrice = resting->order.price;

        trades.push_back(Trade{resting->order.id, incoming.id, executionPrice, tradedQty});

        incoming.quantity -= tradedQty;
        resting->order.quantity -= tradedQty;

        if (resting->order.quantity == 0) {
            level.remove(resting);
            orderIndex_.erase(resting->order.id);
        } else {
            level.totalQuantity -= tradedQty;
        }

        if (level.empty()) {
            buyBook_.erase(bestBuyIt);
        }
    }

    if (incoming.quantity > 0) {
        Node* node = createNode(incoming);
        addToBook(node);
    }

    return trades;
}

std::string MatchingEngine::printBook() const {
    std::ostringstream oss;

    oss << "SELL:\n";
    for (const auto& [price, level] : sellBook_) {
        const Node* cur = level.head;
        while (cur) {
            oss << cur->order.id << " "
                << sideToString(cur->order.side) << " "
                << cur->order.price << " "
                << cur->order.quantity << " "
                << cur->order.timestamp << "\n";
            cur = cur->next;
        }
    }

    oss << "BUY:\n";
    for (const auto& [price, level] : buyBook_) {
        const Node* cur = level.head;
        while (cur) {
            oss << cur->order.id << " "
                << sideToString(cur->order.side) << " "
                << cur->order.price << " "
                << cur->order.quantity << " "
                << cur->order.timestamp << "\n";
            cur = cur->next;
        }
    }

    return oss.str();
}

std::string MatchingEngine::tradesToString(const std::vector<Trade>& trades) {
    std::ostringstream oss;
    if (trades.empty()) {
        return "OK";
    }

    oss << "TRADES:";
    for (const auto& t : trades) {
        oss << " [" << t.buyOrderId
            << " vs " << t.sellOrderId
            << " @ " << t.price
            << " x " << t.quantity << "]";
    }
    return oss.str();
}

std::string MatchingEngine::executeCommand(const std::string& line) {
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;

    if (cmd.empty()) {
        return "ERROR: empty command";
    }

    try {
        if (cmd == "NEW") {
            std::string id, sideStr;
            int price, qty;
            iss >> id >> sideStr >> price >> qty;

            if (!iss) {
                return "ERROR: usage NEW <id> <BUY|SELL> <price> <qty>";
            }

            Side side;
            if (sideStr == "BUY") {
                side = Side::BUY;
            } else if (sideStr == "SELL") {
                side = Side::SELL;
            } else {
                return "ERROR: side must be BUY or SELL";
            }

            return tradesToString(newOrder(id, side, price, qty));
        }

        if (cmd == "CANCEL") {
            std::string id;
            iss >> id;
            if (!iss) {
                return "ERROR: usage CANCEL <id>";
            }
            return cancelOrder(id) ? "CANCELLED" : "NOT FOUND";
        }

        if (cmd == "MODIFY") {
            std::string id;
            int price, qty;
            iss >> id >> price >> qty;
            if (!iss) {
                return "ERROR: usage MODIFY <id> <new_price> <new_qty>";
            }
            auto trades = modifyOrder(id, price, qty);
            return trades.empty() ? "MODIFIED" : "MODIFIED " + tradesToString(trades);
        }

        if (cmd == "PRINT") {
            return printBook();
        }

        return "ERROR: unknown command";
    } catch (const std::exception& ex) {
        return std::string("ERROR: ") + ex.what();
    }
}