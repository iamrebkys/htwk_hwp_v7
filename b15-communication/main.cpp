// g++ -std=c++17 -O3 -pthread \
    main.cpp \
    hardware.cpp \
    protocol.cpp \
    receiver.cpp \
    input.cpp \
    sender.cpp \
    -o main -lb15fdrv
// ./main A 30 < send.bin > received.bin
// ./main B 30 < send.bin > received.bin

#include "communication.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <thread>

int main(int argc, char** argv) {
    if (argc < 2 || (argv[1][0] != 'A' && argv[1][0] != 'B')) {
        std::cerr << "usage: " << argv[0] << " A|B [idle_exit_s]" << std::endl;
        return 1;
    }
    bool roleA = argv[1][0] == 'A';
    int idleS = argc > 2 ? std::atoi(argv[2]) : 10;

    initHardware(roleA);
    lastRxMs = nowMs();
    std::cerr << "[INIT] Rolle " << argv[1] << std::endl;

    std::thread rx(rxLoop), in(stdinLoop);
    txLoop(idleS);
    running = false;
    rx.join();
    // txLoop returns only after stdinEof, so the input thread can be joined.
    in.join();

    std::fflush(stdout);
    std::cerr << "[DONE]" << std::endl;
    return 0;
}
