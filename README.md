# Tradesocio Take-Home Assignment – Concurrent Order Matching Engine

## Overview

This project implements an in-memory order matching engine in C++17.

The solution supports:
- NEW
- CANCEL
- MODIFY
- PRINT

It follows the required matching behavior:
- BUY orders match against the lowest available SELL orders
- SELL orders match against the highest available BUY orders
- price-time priority is preserved
- partial fills are supported

In addition to the required functionality, this submission includes an optional concurrency bonus using a producer-consumer design.

---

## Design Summary

The solution is organized into two layers.

### 1. Core Matching Engine
The core MatchingEngine is responsible for:
- maintaining the in-memory order book
- enforcing price-time priority
- processing order creation, cancellation, modification, and matching
- generating printable order book output

### 2. Concurrency Layer
The ConcurrentMatchingEngine adds optional concurrency support using:
- multiple producer threads submitting commands
- a single consumer worker thread processing commands in sequence

This keeps order book mutation deterministic and thread-safe while still demonstrating a practical concurrency model.

---

## Data Structures

### BUY Book
- std::map<int, PriceLevel, std::greater<int>>
- keeps highest BUY price at the front

### SELL Book
- std::map<int, PriceLevel, std::less<int>>
- keeps lowest SELL price at the front

### Per Price Level
- doubly linked list of orders
- preserves FIFO order for orders at the same price level

### Order Lookup
- std::unordered_map<std::string, OrderRef>
- enables fast lookup for CANCEL and MODIFY

---

## Matching Logic

### Rules implemented
- incoming BUY matches the best available SELL prices first
- incoming SELL matches the best available BUY prices first
- within the same price, earlier orders get priority
- partial fills are allowed
- remaining unmatched quantity rests in the book

### Trade Price
This implementation uses the resting order's price as the execution price.

### MODIFY Behavior
MODIFY is implemented as cancel-and-reinsert:
- the order keeps the same ID
- it receives a new timestamp
- it loses previous queue priority

This is a fair and common interpretation because changing an order should not preserve its original time priority.

---

## Concurrency Bonus

The concurrency layer uses a producer-consumer model built with:
- std::queue
- std::mutex
- std::condition_variable
- std::thread
- std::promise / std::future

### Why this design
A matching engine is highly order-sensitive and fairness-sensitive. Instead of allowing multiple threads to mutate the order book directly, this design serializes all order book updates through a single worker thread.

Benefits:
- avoids race conditions in core matching logic
- preserves deterministic processing order
- keeps the implementation simpler and safer
- still supports concurrent command submission from multiple clients

---

## Time Complexity

Let P be the number of active price levels.

- Add order: O(log P)
- Cancel order: O(1) lookup + O(log P) cleanup
- Modify order: cancel + reinsert
- Best bid / ask access: O(log P)
- Matching: proportional to the number of fills processed

---

## Build Instructions

```bash
mkdir build
cd build
cmake ..
cmake --build .