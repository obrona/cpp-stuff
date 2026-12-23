#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

// ---------- Thread-safe blocking queue ----------
template <typename T>
class BlockingQueue {
public:
    void push(T value) {
        {
            std::lock_guard<std::mutex> lock(m_);
            if (closed_) return;
            q_.push(std::move(value));
        }
        cv_.notify_one();
    }

    // Blocks until a message arrives. Returns nullopt once the queue is closed and empty.
    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(m_);
        cv_.wait(lock, [&] { return !q_.empty() || closed_; });
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front());
        q_.pop();
        return v;
    }

    // Returns right away, with nullopt if nothing is waiting.
    std::optional<T> try_pop() {
        std::lock_guard<std::mutex> lock(m_);
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front());
        q_.pop();
        return v;
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(m_);
            closed_ = true;
        }
        cv_.notify_all();
    }

private:
    std::queue<T> q_;
    std::mutex m_;
    std::condition_variable cv_;
    bool closed_ = false;
};

// ---------- Broker ----------
template <typename Message>
class PubSub {
public:
    using Queue = BlockingQueue<Message>;

    // The subscriber owns the queue. The broker keeps only a weak_ptr to it,
    // so when the subscriber drops the shared_ptr it is unsubscribed automatically.
    std::shared_ptr<Queue> subscribe(const std::string& topic) {
        auto q = std::make_shared<Queue>();
        std::lock_guard<std::mutex> lock(m_);
        subs_[topic].emplace_back(q);
        return q;
    }

    void publish(const std::string& topic, const Message& msg) {
        std::vector<std::shared_ptr<Queue>> targets;
        {
            std::lock_guard<std::mutex> lock(m_);
            auto it = subs_.find(topic);
            if (it == subs_.end()) return;
            auto& list = it->second;
            // Collect the live queues and remove any that have expired.
            list.erase(std::remove_if(list.begin(), list.end(),
                           [&](const std::weak_ptr<Queue>& w) {
                               if (auto q = w.lock()) { targets.push_back(q); return false; }
                               return true;
                           }),
                       list.end());
        }
        for (auto& q : targets) q->push(msg);  // push happens after the broker lock is released
    }

    // Wakes every subscriber so its pop() loop can exit.
    void shutdown() {
        std::lock_guard<std::mutex> lock(m_);
        for (auto& [_, list] : subs_)
            for (auto& w : list)
                if (auto q = w.lock()) q->close();
    }

private:
    std::unordered_map<std::string, std::vector<std::weak_ptr<Queue>>> subs_;
    std::mutex m_;
};

// ---------- Demo ----------
int main() {
    PubSub<std::string> bus;

    auto qA = bus.subscribe("news");
    auto qB = bus.subscribe("news");

    std::thread a([qA] {
        while (auto msg = qA->pop()) std::cout << "[A] " << *msg << '\n';
        std::cout << "[A] done\n";
    });
    std::thread b([qB] {
        while (auto msg = qB->pop()) std::cout << "[B] " << *msg << '\n';
        std::cout << "[B] done\n";
    });

    for (int i = 0; i < 3; ++i) {
        bus.publish("news", "msg " + std::to_string(i));
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    bus.shutdown();
    a.join();
    b.join();
}