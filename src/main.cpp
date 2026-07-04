#include "../include/kernel/KernelSimulator.hpp"

int main()
{
    KernelSimulator kernel;
    kernel.initializeSimulation();
    kernel.runSimulation();
    return 0;
}