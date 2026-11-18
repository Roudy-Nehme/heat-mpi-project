CXX = g++
CXXFLAGS = -std=c++17 -O2 -ffp-contract=off -Wall -Wextra

.PHONY: all clean

all: heat

heat: src/heat.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -f heat
