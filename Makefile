CXX = g++
BOOST_ROOT ?= $(CURDIR)/boost_1_91_0
CXXFLAGS = -I$(BOOST_ROOT) -Isrc/lib -std=c++17 -Wall
LDFLAGS = -L$(BOOST_ROOT)/stage/lib -Wl,-rpath,$(BOOST_ROOT)/stage/lib
LIBS = -lboost_json

# Directories
SRC_DIR = src
LIB_DIR = $(SRC_DIR)/lib
BUILD_DIR = build
BIN_DIR = $(BUILD_DIR)/bin
OBJ_DIR = $(BUILD_DIR)/obj

# Core Library
LIB_OBJ = $(OBJ_DIR)/lib/maelstrom.o

# Challenges (subdirectories of src, excluding lib)
CHALLENGE_DIRS = $(filter-out $(LIB_DIR), $(shell find $(SRC_DIR) -maxdepth 1 -mindepth 1 -type d))
CHALLENGE_NAMES = $(notdir $(CHALLENGE_DIRS))
TARGETS = $(patsubst %, $(BIN_DIR)/%, $(CHALLENGE_NAMES))

all: $(TARGETS)

# Rule to build core library
$(LIB_OBJ): $(LIB_DIR)/maelstrom.cpp $(LIB_DIR)/maelstrom.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule for challenge binaries (only compile main.cpp, which includes other .cpp files)
$(BIN_DIR)/%: $(SRC_DIR)/%/main.cpp $(LIB_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $< $(LIB_OBJ) -o $@ $(LIBS)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
