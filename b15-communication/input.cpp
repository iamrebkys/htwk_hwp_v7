#include "communication.hpp"
#include <deque>
#include <mutex>
#include <unistd.h>

std::atomic<bool> stdinEof{false};

namespace {
std::mutex inMtx;
std::deque<uint8_t> inQ;
}

void stdinLoop() {
    uint8_t b[MAXP];
    while (true) {
        ssize_t n = read(0, b, MAXP);
        if (n <= 0) break;
        std::lock_guard<std::mutex> l(inMtx);
        inQ.insert(inQ.end(), b, b + n);
    }
    stdinEof = true;
}

bool takeInputBlock(std::vector<uint8_t>& block) {
    std::lock_guard<std::mutex> l(inMtx);
    if (inQ.empty()) return false;
    block.clear();
    while (!inQ.empty() && static_cast<int>(block.size()) < MAXP) {
        block.push_back(inQ.front());
        inQ.pop_front();
    }
    return true;
}

bool inputEmpty() {
    std::lock_guard<std::mutex> l(inMtx);
    return inQ.empty();
}
