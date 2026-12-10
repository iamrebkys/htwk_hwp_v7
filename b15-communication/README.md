# B15 communication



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



## Run

Computer A: `./main A`  
Computer B: `./main B`

Pipe test (start both close together):

    echo "Hello from A" | ./main A 30
    echo "Hello from B" | ./main B 30

File transfer (use opposite roles on the two machines):

    ./main A 30 < send.bin > received.bin
    ./main B 30 < send.bin > received.bin


