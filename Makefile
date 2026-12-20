CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

all: niitos

niitos: niitos.cpp
	$(CXX) $(CXXFLAGS) niitos.cpp -o niitos

clean:
	rm -f niitos run.log errors.log summary.txt background.log automation_menu.txt simulator_fifo
