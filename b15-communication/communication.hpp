#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

// Protocol constants and timing (milliseconds).
enum : uint8_t { T_DATA = 1, T_ACK = 2, T_NAK = 3 };
inline constexpr int MAXP = 16;
inline constexpr int SYM_MS = 15;
inline constexpr int RESYNC_MS = 150;
inline constexpr int GAP_MS = 200;
inline constexpr int ACK_TIMEOUT_MS = 5000;

// hardware.cpp: B15 access and physical symbols.
void initHardware(bool roleA);
int readNibble();
void sendSymbol(int sym);
long long nowMs();

// protocol.cpp: byte encoding, parity, checksum and frame construction.
uint8_t checksum(const uint8_t* d, std::size_t n);
uint8_t parity(uint8_t b);
void sendByte(uint8_t b);
void sendFrame(uint8_t type, uint8_t seq, const uint8_t* p, int len);

// receiver.cpp: decoding and frame validation.
extern std::atomic<bool> running;
extern std::atomic<long long> lastRxMs;
void rxLoop();

// input.cpp: STDIN and input buffering.
extern std::atomic<bool> stdinEof;
void stdinLoop();
bool takeInputBlock(std::vector<uint8_t>& block);
bool inputEmpty();

// sender.cpp: ACK/NAK notifications and stop-and-wait ARQ.
void queueCtrl(uint8_t type, uint8_t seq);
void notifyAck(uint8_t seq);
void notifyNak();
void txLoop(int idleS);
