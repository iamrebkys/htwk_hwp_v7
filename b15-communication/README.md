# B15 communication — modular version of error.cpp

This version separates the original code by responsibility. It uses the same wire format, timing, A/B roles, checksum, parity and Stop-and-Wait ARQ logic.

| File | Responsibility |
| --- | --- |
| main.cpp | Program startup, role selection and thread lifecycle |
| communication.hpp | Shared declarations, frame types and timing constants |
| hardware.cpp | DDRA, PORTA, PINA, clock edges and driver mutex |
| protocol.cpp | Byte encoding, parity, checksum and frame construction |
| receiver.cpp | Clock detection, byte decoding, frame validation and output |
| input.cpp | STDIN, input queue and extraction of blocks up to 16 bytes |
| sender.cpp | DATA, ACK, NAK, sequence numbers and retransmissions |
| Makefile | Build the error executable |

## Build on both B15 computers

    make

Or:

    g++ -std=c++17 -O3 -pthread main.cpp hardware.cpp protocol.cpp receiver.cpp input.cpp sender.cpp -o error -lb15fdrv

Do not compile the old error.cpp alongside these files. It contains another main and duplicate definitions.

## Run

Computer A: `./error A`  
Computer B: `./error B`

Pipe test (start both close together):

    echo "Hello from A" | ./error A 30
    echo "Hello from B" | ./error B 30

File transfer (use opposite roles on the two machines):

    ./error A 30 < send.bin > received.bin
    ./error B 30 < send.bin > received.bin

## Scope and limitations

Two small safety changes: zero-length control frames no longer use a null pointer in the vector insertion, and the input thread is joined after EOF rather than detached. The original timing values are now compile-time constants in the header.

Existing protocol limitations were intentionally left unchanged: unbounded input buffering, unlimited retries, permissive handling of unexpected sequence numbers, parity reserved bits, frame resynchronization, startup/termination timing, and error detection strength. This is a refactor, not a protocol redesign.
