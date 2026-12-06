CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -O1

SRC := controller_test.cpp ../firmware/Controller.cpp
BIN := controller_test

.PHONY: test clean

test: $(BIN)
	./$(BIN)

$(BIN): $(SRC) ../firmware/Controller.h ../firmware/TempAverage.h ../firmware/config.h
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

clean:
	rm -f $(BIN)
