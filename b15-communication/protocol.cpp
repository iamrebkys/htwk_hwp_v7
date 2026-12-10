#include "communication.hpp"
#include <chrono>
#include <thread>

// Negative 8-bit sum: the sum of all frame bytes including CHK is zero.
uint8_t checksum(const uint8_t* d, std::size_t n) {
    uint8_t s = 0;
    for (std::size_t i = 0; i < n; i++) s += d[i];
    return static_cast<uint8_t>(-s);
}

// Even parity across the eight data bits.
uint8_t parity(uint8_t b) {
    b ^= b >> 4;
    b ^= b >> 2;
    b ^= b >> 1;
    return b & 1;
}

void sendByte(uint8_t b) {
    sendSymbol(0x4 | ((b >> 6) & 3)); // 1 d7 d6
    sendSymbol((b >> 3) & 7);         // d5 d4 d3
    sendSymbol(b & 7);                // d2 d1 d0
    sendSymbol(parity(b));            // 0 0 P
}

void sendFrame(uint8_t type, uint8_t seq, const uint8_t* p, int len) {
    std::vector<uint8_t> f = {type, seq, static_cast<uint8_t>(len)};
    // ACK and NAK have no payload; avoid arithmetic on a null pointer.
    if (len > 0) f.insert(f.end(), p, p + len);
    f.push_back(checksum(f.data(), f.size()));
    for (uint8_t b : f) sendByte(b);
    std::this_thread::sleep_for(std::chrono::milliseconds(GAP_MS));
}
