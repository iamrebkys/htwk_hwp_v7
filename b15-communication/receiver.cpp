#include "communication.hpp"
#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

std::atomic<bool> running{true};
std::atomic<long long> lastRxMs{0};

namespace {
uint8_t expectSeq = 0;

void processFrame(const std::vector<uint8_t>& f, bool parityBad) {
    uint8_t sum = 0;
    for (uint8_t b : f) sum += b;
    if (parityBad || sum != 0) {
        std::cerr << "[RX] " << (parityBad ? "Paritaetsfehler" : "Pruefsummenfehler")
                  << " -> NAK" << std::endl;
        queueCtrl(T_NAK, 0);
        return;
    }
    uint8_t type = f[0], seq = f[1], len = f[2];
    if (type == T_DATA) {
        if (seq == expectSeq) {
            std::fwrite(&f[3], 1, len, stdout);
            std::fflush(stdout);
            expectSeq++;
        } else {
            std::cerr << "[RX] Duplikat seq=" << static_cast<int>(seq)
                      << " (erneut ACK)" << std::endl;
        }
        queueCtrl(T_ACK, seq);
    } else if (type == T_ACK) {
        notifyAck(seq);
    } else if (type == T_NAK) {
        std::cerr << "[RX] NAK erhalten" << std::endl;
        notifyNak();
    }
}
}

void rxLoop() {
    int last = readNibble() & 1;
    int symIdx = 0, cur = 0;
    bool parityBad = false;
    std::vector<uint8_t> buf;
    long long lastSym = nowMs();

    while (running) {
        int nib = readNibble();
        int c = nib & 1, sym = nib >> 1;
        long long t = nowMs();

        if (c != last) {
            last = c;
            lastSym = t;
            lastRxMs = t;

            if (symIdx == 0) {
                // Wait for the sync bit at the beginning of a byte.
                if (sym & 4) {
                    cur = (sym & 3) << 6;
                    symIdx = 1;
                }
            } else if (symIdx == 1) {
                cur |= sym << 3;
                symIdx = 2;
            } else if (symIdx == 2) {
                cur |= sym;
                symIdx = 3;
            } else {
                // Fourth symbol contains the parity bit.
                if ((sym & 1) != parity(static_cast<uint8_t>(cur))) parityBad = true;
                symIdx = 0;
                buf.push_back(static_cast<uint8_t>(cur));

                if (buf.size() >= 3) {
                    if (buf[2] > MAXP) {
                        std::cerr << "[RX] ungueltige Laenge" << std::endl;
                        buf.clear();
                        parityBad = false;
                    } else if (buf.size() == static_cast<std::size_t>(3 + buf[2] + 1)) {
                        processFrame(buf, parityBad);
                        buf.clear();
                        parityBad = false;
                    }
                }
            }
        } else if ((symIdx || !buf.empty()) && t - lastSym > RESYNC_MS) {
            std::cerr << "[RX] Frame-Timeout, Resync" << std::endl;
            symIdx = 0;
            buf.clear();
            parityBad = false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
