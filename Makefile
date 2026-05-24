CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -fPIC -pthread -I./include -I./example

# Directories
SRC_DIR = src
INC_DIR = include
OBJ_DIR = out/obj
LIB_DIR = out/lib
BIN_DIR = out/bin

# Targets
LIB_TARGET = $(LIB_DIR)/librpc_art.a
SERVER1_TARGET = $(BIN_DIR)/server_process1
SERVER2_TARGET = $(BIN_DIR)/server_process2
CLIENT_TARGET = $(BIN_DIR)/client_process

# Sources and Objects
LIB_SRCS = $(wildcard $(SRC_DIR)/*.cpp)
LIB_OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(LIB_SRCS))

# Rules
all: create_dirs $(LIB_TARGET) $(SERVER1_TARGET) $(SERVER2_TARGET) $(CLIENT_TARGET)

create_dirs:
	mkdir -p $(OBJ_DIR) $(LIB_DIR) $(BIN_DIR)

# Build Static Library
$(LIB_TARGET): $(LIB_OBJS)
	ar rcs $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Build Examples
$(SERVER1_TARGET): example/server_process1.cpp $(LIB_TARGET)
	$(CXX) $(CXXFLAGS) -o $@ $< -L$(LIB_DIR) -lrpc_art

$(SERVER2_TARGET): example/server_process2.cpp $(LIB_TARGET)
	$(CXX) $(CXXFLAGS) -o $@ $< -L$(LIB_DIR) -lrpc_art

$(CLIENT_TARGET): example/client_process.cpp $(LIB_TARGET)
	$(CXX) $(CXXFLAGS) -o $@ $< -L$(LIB_DIR) -lrpc_art

clean:
	rm -rf out

.PHONY: all create_dirs clean
