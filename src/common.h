// common.h - shared types and small helpers used by all four modules.
#pragma once

#include <algorithm>
#include <cctype>
#include <chrono>
#include <string>
#include <vector>

namespace sn {

// A registered user of the social network.
struct User {
    int id = 0;
    std::string name;
    int followers = 0;
};

// A post written by a user.
struct Post {
    int id = 0;
    int userId = 0;
    std::string text;
    int likes = 0;
    int timestamp = 0;  // larger = newer
};

// A pending notification for a user.
struct Notification {
    int userId = 0;
    std::string message;
};

// Lower-case copy of a string (used for case-insensitive search).
inline std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Simple wall-clock timer based on std::chrono::steady_clock.
class Timer {
public:
    Timer() { restart(); }
    void restart() { start_ = std::chrono::steady_clock::now(); }
    double elapsedMs() const {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start_).count();
    }

private:
    std::chrono::steady_clock::time_point start_;
};

}  // namespace sn
