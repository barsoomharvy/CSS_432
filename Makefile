# Builds every program in this repo into bin/.
# Requires g++ with C++17 on Linux or macOS (POSIX sockets and pthreads).

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -O2 -pthread
BIN      = bin

PROGRAMS = $(BIN)/tcp-server $(BIN)/tcp-client \
           $(BIN)/http-server $(BIN)/http-retriever \
           $(BIN)/reliable-udp \
           $(BIN)/switch-router-demo \
           $(BIN)/aspire-server $(BIN)/aspire-client

all: $(PROGRAMS)

$(BIN):
	mkdir -p $(BIN)

$(BIN)/tcp-server: 01-tcp-write-performance/server.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ $<
$(BIN)/tcp-client: 01-tcp-write-performance/client.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(BIN)/http-server: 02-http-server-and-client/server2.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ $<
$(BIN)/http-retriever: 02-http-server-and-client/retriever.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(BIN)/reliable-udp: $(wildcard 03-reliable-udp/*.cpp 03-reliable-udp/*.h) | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ $(wildcard 03-reliable-udp/*.cpp)

# main.cpp #includes router.cpp and switch.cpp directly
$(BIN)/switch-router-demo: $(wildcard 04-switch-and-router/*.cpp) | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ 04-switch-and-router/main.cpp

$(BIN)/aspire-server: 05-aspire-game-server/AspireServer.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ $<
$(BIN)/aspire-client: 05-aspire-game-server/AspireClient.cpp | $(BIN)
	$(CXX) $(CXXFLAGS) -o $@ $<

clean:
	rm -rf $(BIN)

.PHONY: all clean
