#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <string>
#include <sstream>
#include <chrono>
#include <cstdint>

// -------- ThreadSafeQueue ----------
template <typename T>
class ThreadSafeQueue {
private:
    std::queue<T> q;
    mutable std::mutex m;
    std::condition_variable cv;

public:
    void push(const T& value) {
        {
            std::lock_guard<std::mutex> lock(m);
            q.push(value);
        }
        cv.notify_one();
    }

    T wait_and_pop() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [this]{ return !q.empty(); });
        T value = q.front();
        q.pop();
        return value;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(m);
        return q.empty();
    }
};

// -------- Time Utility ----------
inline uint64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
}

// -------- Packet Utilities ----------
namespace CommonUtils {
    // Serialize: timestamp|type|value\n
    inline std::string make_packet_text(uint64_t ts, char type, const std::string& value) {
        std::ostringstream oss;
        oss << ts << "|" << type << "|" << value << "\n";
        return oss.str();
    }

    // Parse packet string
    inline bool parse_packet_text(const std::string& line, uint64_t& ts, char& type, std::string& value) {
        std::istringstream iss(line);
        std::string ts_str;
        if (!std::getline(iss, ts_str, '|')) return false;
        if (!(iss >> type)) return false;
        iss.get(); // skip '|'
        if (!std::getline(iss, value)) return false;
        try {
            ts = std::stoull(ts_str);
        } catch (...) {
            return false;
        }
        return true;
    }
}