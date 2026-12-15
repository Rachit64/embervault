#pragma once

#include <condition_variable>
#include <exception>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

namespace engine {

// One slot total: queued, loading, or ready. There is no unbounded request
// queue, and a slow consumer cannot have its result silently overwritten.
template<class Request, class Result>
class Prefetch {
    enum class State { idle, queued, loading, ready };
    State state_ = State::idle;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stopping_ = false;
    std::optional<Request> request_;
    std::optional<Result> result_;
    std::exception_ptr error_;
    std::function<Result(Request)> load_;
    std::thread thread_;

    void work() {
        std::unique_lock lock(mutex_);
        for (;;) {
            wake_.wait(lock, [&] { return stopping_ || state_ == State::queued; });
            if (stopping_) return;
            auto input = std::move(*request_);
            request_.reset();
            state_ = State::loading;
            lock.unlock();

            std::optional<Result> output;
            std::exception_ptr error;
            try { output.emplace(load_(std::move(input))); }
            catch (...) { error = std::current_exception(); }

            lock.lock();
            result_ = std::move(output);
            error_ = error;
            state_ = State::ready;
        }
    }

public:
    explicit Prefetch(std::function<Result(Request)> load)
        : load_(std::move(load)), thread_([this] { work(); }) {}
    Prefetch(const Prefetch&) = delete;
    Prefetch& operator=(const Prefetch&) = delete;

    ~Prefetch() {
        {
            std::lock_guard lock(mutex_);
            stopping_ = true;
        }
        wake_.notify_one();
        thread_.join();
    }

    bool submit(Request input) {
        std::lock_guard lock(mutex_);
        if (state_ != State::idle) return false;
        request_.emplace(std::move(input));
        state_ = State::queued;
        wake_.notify_one();
        return true;
    }

    std::optional<Result> poll() {
        std::lock_guard lock(mutex_);
        if (state_ != State::ready) return std::nullopt;
        state_ = State::idle;
        if (error_) std::rethrow_exception(std::exchange(error_, nullptr));
        return std::exchange(result_, std::nullopt);
    }
};

} // namespace engine
