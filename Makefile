CXX = g++
BOOST_ROOT ?= /home/apurba/Workplace/DistributedSystems/boost_1_91_0
CXXFLAGS = -I./src -I$(BOOST_ROOT) -std=c++17 -Wall
LDFLAGS = -L$(BOOST_ROOT)/stage/lib -Wl,-rpath,$(BOOST_ROOT)/stage/lib
LIBS = -lboost_json

# Directories
SRC_DIR = src
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_DIR = $(BUILD_DIR)/bin

# Library files (shared by all solutions)
LIB_SRC = $(SRC_DIR)/maelstrom.cpp
LIB_OBJ = $(OBJ_DIR)/maelstrom.o

# Identify all solution files (any .cpp that isn't the library)
SOLUTIONS_SRC = $(filter-out $(LIB_SRC), $(wildcard $(SRC_DIR)/*.cpp))
# Turn "src/echo.cpp" into "build/bin/echo"
TARGETS = $(patsubst $(SRC_DIR)/%.cpp, $(BIN_DIR)/%, $(SOLUTIONS_SRC))

all: $(TARGETS)

# Rule to link the final binaries
$(BIN_DIR)/%: $(OBJ_DIR)/%.o $(LIB_OBJ) | $(BIN_DIR)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LIBS)

# Rule to compile library object
$(LIB_OBJ): $(LIB_SRC) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule to compile solution objects
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Create directories if they don't exist
$(BIN_DIR) $(OBJ_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
