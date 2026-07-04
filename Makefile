CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -pthread

SRC = src/main.cpp \
      src/pcb/PCB.cpp \
      src/scheduler/Scheduler.cpp \
      src/kernel/KernelSimulator.cpp \
      src/memory/PageTable.cpp \
      src/memory/MemoryManager.cpp \
      src/resources/ResourceManager.cpp

OUT = kernel_sim

all:
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT)

run:
	./$(OUT)

clean:
	rm -f $(OUT)