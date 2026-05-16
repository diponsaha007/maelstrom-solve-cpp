# Compiler.
CXX = g++

# Path to your Boost installation. Override when invoking make:
#   make BOOST_ROOT=/path/to/boost
BOOST_ROOT ?= /home/apurba/Workplace/DistributedSystems/boost_1_91_0

# Compiler flags.
CXXFLAGS = -I. -I$(BOOST_ROOT) -std=c++17

# Linker flags. Use Boost's staged lib dir if present and embed rpath.
LDFLAGS = -L$(BOOST_ROOT)/stage/lib -Wl,-rpath,$(BOOST_ROOT)/stage/lib

# Debugging flag.
DEBUG ?= 0

ifeq ($(DEBUG), 1)
	CXXFLAGS += -g
endif

# Libraries.
LIBS = -lboost_json

# Source files.
SRC = maelstrom.cpp echo.cpp

# Object files.
OBJ = $(SRC:.cpp=.o)

# Target binary.
TARGET = echo

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(LDFLAGS) $(OBJ) -o $(TARGET) $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)
