CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
TARGET   = tictactoe

all: $(TARGET)

$(TARGET): main.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp

clean:
	rm -f $(TARGET)

.PHONY: all clean
