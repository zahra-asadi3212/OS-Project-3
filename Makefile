CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -pthread -Iinclude

TARGET = minijudge
SRC = $(wildcard src/*.cpp)
HEADERS = $(wildcard include/*.hpp)
.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
