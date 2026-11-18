CXX = g++
MPICXX = mpicxx
CXXFLAGS = -std=c++17 -O2 -ffp-contract=off -Wall -Wextra

.PHONY: all clean

all: heat heat_strips

heat: src/heat.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

heat_strips: src/heat_strips.cpp
	$(MPICXX) $(CXXFLAGS) -DOMPI_SKIP_MPICXX=1 $< -o $@

clean:
	rm -f heat heat_strips
