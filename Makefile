CXX = g++
BOOST_ROOT ?= $(CURDIR)/boost_1_91_0
CXXFLAGS = -I$(BOOST_ROOT) -std=c++17 -Wall
LDFLAGS = -L$(BOOST_ROOT)/stage/lib -Wl,-rpath,$(BOOST_ROOT)/stage/lib
LIBS = -lboost_json

# Directories
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = $(BUILD_DIR)/bin
OBJ_DIR = $(BUILD_DIR)/obj

# Challenges are subdirectories of src
CHALLENGE_DIRS = $(shell find $(SRC_DIR) -maxdepth 1 -mindepth 1 -type d)
CHALLENGE_NAMES = $(notdir $(CHALLENGE_DIRS))
TARGETS = $(patsubst %, $(BIN_DIR)/%, $(CHALLENGE_NAMES))

all: $(TARGETS)

# Rule to build each challenge
$(BIN_DIR)/%: $(OBJ_DIR)/%/main.o $(OBJ_DIR)/%/maelstrom.o
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LIBS)

# Compile main.cpp
$(OBJ_DIR)/%/main.o: $(SRC_DIR)/%/main.cpp $(SRC_DIR)/%/maelstrom.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(SRC_DIR)/$* -c $< -o $@

# Compile maelstrom.cpp
$(OBJ_DIR)/%/maelstrom.o: $(SRC_DIR)/%/maelstrom.cpp $(SRC_DIR)/%/maelstrom.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(SRC_DIR)/$* -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
