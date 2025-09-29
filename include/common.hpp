#pragma once
#include <string>
#include <sstream>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <cstdint>
#include <iostream>

namespace CommonUtils {

// Thread-safe queue
template<typename T>
class ThreadSafeQueue {
    std::queue<T> q;
    std::mutex m;
    std::condition_variable cv;
public:
    void push(const T& val) {
        std::lock_guard<std::mutex> lk(m);
        q.push(val);
        cv.notify_one();
    }
    T wait_and_pop() {
        std::unique_lock<std::mutex> lk(m);
        cv.wait(lk, [this]{ return !q.empty(); });
        T val = q.front(); q.pop();
        return val;
    }
};

// Packet helper: text-based
inline bool parse_packet_text(const std::string &line, uint64_t &ts, char &type, std::string &valstr) {
    std::istringstream ss(line);
    if (!(ss >> ts >> type >> valstr)) return false;
    return true;
}

// Make packet
inline std::string make_packet_text(uint64_t ts, char type, const std::string &val) {
    return std::to_string(ts) + " " + type + " " + val + "\n";
}

// Current timestamp in ms
inline uint64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
}

} // namespace CommonUtils
