#include "concurrent_engine.hpp"

#include <stdexcept>
#include <utility>

ConcurrentMatchingEngine::ConcurrentMatchingEngine() {
    worker_ = std::thread(&ConcurrentMatchingEngine::workerLoop, this);
}

ConcurrentMatchingEngine::~ConcurrentMatchingEngine() {
    stop();
}

std::string ConcurrentMatchingEngine::submit(const std::string& command) {
    Request request;
    request.command = command;
    std::future<std::string> future = request.promise.get_future();

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopping_) {
            throw std::runtime_error("Engine is stopping; cannot accept new commands");
        }
        queue_.push(std::move(request));
    }

    cv_.notify_one();
    return future.get();
}

void ConcurrentMatchingEngine::stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopping_) {
            return;
        }
        stopping_ = true;
    }

    cv_.notify_all();

    if (worker_.joinable()) {
        worker_.join();
    }
}

void ConcurrentMatchingEngine::workerLoop() {
    while (true) {
        Request request;

        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] {
                return stopping_ || !queue_.empty();
            });

            if (stopping_ && queue_.empty()) {
                break;
            }

            request = std::move(queue_.front());
            queue_.pop();
        }

        try {
            std::string response = engine_.executeCommand(request.command);
            request.promise.set_value(response);
        } catch (...) {
            request.promise.set_exception(std::current_exception());
        }
    }
}