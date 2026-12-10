CXX ?= g++
CXXFLAGS ?= -std=c++17 -O3 -Wall -Wextra
LDLIBS += -lb15fdrv -pthread
SOURCES = main.cpp hardware.cpp protocol.cpp receiver.cpp input.cpp sender.cpp

.PHONY: all clean
all: error

error: $(SOURCES) communication.hpp
	$(CXX) $(CXXFLAGS) -pthread $(SOURCES) -o $@ $(LDLIBS)

clean:
	rm -f error
