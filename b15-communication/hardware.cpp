#include "communication.hpp"
#include <b15f/b15f.h>
#include <chrono>
#include <mutex>
#include <thread>

namespace {
B15F& drv = B15F::getInstance();
std::mutex devMtx;
int OUT_SHIFT;
int IN_SHIFT;
int txClk = 0;
}

long long nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

void initHardware(bool roleA) {
    OUT_SHIFT = roleA ? 0 : 4;
    IN_SHIFT = roleA ? 4 : 0;
    drv.setRegister(&DDRA, roleA ? 0x0F : 0xF0);
    drv.setRegister(&PORTA, 0);
}

void sendSymbol(int sym) {
    txClk ^= 1; // Each clock edge signals a new symbol.
    uint8_t v = static_cast<uint8_t>((((sym & 7) << 1) | txClk) << OUT_SHIFT);
    {
        std::lock_guard<std::mutex> l(devMtx);
        drv.setRegister(&PORTA, v);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(SYM_MS));
}

int readNibble() {
    std::lock_guard<std::mutex> l(devMtx);
    uint8_t v = drv.getRegister(&PINA);
    return (v >> IN_SHIFT) & 0xF;
}
