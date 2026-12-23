CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -pthread -Iinclude

TARGET = minijudge
SRC = $(wildcard src/*.cpp)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
