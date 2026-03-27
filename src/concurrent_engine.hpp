#pragma once

#include "matching_engine.hpp"

#include <condition_variable>
#include <future>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

class ConcurrentMatchingEngine {
public:
    ConcurrentMatchingEngine();
    ~ConcurrentMatchingEngine();

    ConcurrentMatchingEngine(const ConcurrentMatchingEngine&) = delete;
    ConcurrentMatchingEngine& operator=(const ConcurrentMatchingEngine&) = delete;

    std::string submit(const std::string& command);
    void stop();

private:
    struct Request {
        std::string command;
        std::promise<std::string> promise;
    };

    MatchingEngine engine_;
    std::queue<Request> queue_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::thread worker_;
    bool stopping_ = false;

private:
    void workerLoop();
};