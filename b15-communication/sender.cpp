#include "communication.hpp"
#include <array>
#include <chrono>
#include <deque>
#include <iostream>
#include <mutex>
#include <thread>

namespace {
std::mutex ctrlMtx;
std::deque<std::array<uint8_t, 2>> ctrlQ;
std::atomic<int> ackSeq{-1};
std::atomic<bool> nakFlag{false};
}

void queueCtrl(uint8_t type, uint8_t seq) {
    std::lock_guard<std::mutex> l(ctrlMtx);
    ctrlQ.push_back({type, seq});
}

void notifyAck(uint8_t seq) { ackSeq = seq; }
void notifyNak() { nakFlag = true; }

void txLoop(int idleS) {
    uint8_t seq = 0;
    std::vector<uint8_t> cur;
    bool outstanding = false, needSend = false;
    long long deadline = 0;

    while (true) {
        // 1. Send queued control frames before data frames.
        std::array<uint8_t, 2> c;
        bool have = false;
        {
            std::lock_guard<std::mutex> l(ctrlMtx);
            if (!ctrlQ.empty()) {
                c = ctrlQ.front();
                ctrlQ.pop_front();
                have = true;
            }
        }
        if (have) {
            sendFrame(c[0], c[1], nullptr, 0);
            continue;
        }

        // 2. Wait for ACK, or retransmit on NAK / timeout.
        if (outstanding) {
            if (ackSeq == seq) {
                outstanding = false;
                seq++;
                ackSeq = -1;
            } else if (nakFlag) {
                nakFlag = false;
                needSend = true;
                std::cerr << "[TX] Wiederholung (NAK) seq=" << static_cast<int>(seq) << std::endl;
            } else if (nowMs() > deadline) {
                needSend = true;
                std::cerr << "[TX] Wiederholung (Timeout) seq=" << static_cast<int>(seq) << std::endl;
            }
        }
        if (!outstanding && takeInputBlock(cur)) {
            outstanding = needSend = true;
            ackSeq = -1;
            nakFlag = false;
        }
        if (needSend) {
            needSend = false;
            sendFrame(T_DATA, seq, cur.data(), static_cast<int>(cur.size()));
            deadline = nowMs() + ACK_TIMEOUT_MS;
            continue;
        }

        // 3. Exit after STDIN is closed, all frames acknowledged and line idle.
        bool ctrlEmpty;
        {
            std::lock_guard<std::mutex> l(ctrlMtx);
            ctrlEmpty = ctrlQ.empty();
        }
        bool inEmpty = inputEmpty();
        if (stdinEof && inEmpty && !outstanding && ctrlEmpty &&
            nowMs() - lastRxMs > idleS * 1000LL) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}
