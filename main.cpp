#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "pipeline.h"
#include <vector>
#include <algorithm>
#include <iostream>
#include <functional>
#include <memory>

void simulatorOutput(unsigned long int rob_size, unsigned long int iq_size, unsigned long int width, char *trace, processor &proc)
{
    printf("# === Simulator Command =========\n");
    printf("# ./sim %d %d %d %s\n", rob_size, iq_size, width, trace);
    printf("# === Processor Configuration ===\n");
    printf("# ROB_SIZE = %d\n", rob_size);
    printf("# IQ_SIZE = %d\n", iq_size);
    printf("# WIDTH = %d\n", width);
    printf("# === Simulation Results ========\n");
    printf("# Dynamic Instruction Count    = %d\n", 10000);
    printf("# Cycles                       = %d\n", proc.getSimCycle());
    printf("# Instructions Per Cycle (IPC) = %.2f\n", double(10000.0 / proc.getSimCycle()));
}

int main(int argc, char *argv[])
{
    FILE *fp;
    fp = fopen(argv[4], "r");

    std::unique_ptr<processor> Processor = std::make_unique<processor>(strtoul(argv[1], NULL, 10));

    Processor->setWidth(strtoul(argv[3], NULL, 10));
    Processor->setIQsize(strtoul(argv[2], NULL, 10));

    do
    {

        Processor->retire();
        Processor->writeback();
        Processor->execute();
        Processor->issue();
        Processor->dispatch();
        Processor->regRead();
        Processor->rename();
        Processor->decode();
        Processor->fetch(fp);
    } while (Processor->Advance_Cycle());

    simulatorOutput(strtoul(argv[1], NULL, 10), strtoul(argv[2], NULL, 10), strtoul(argv[3], NULL, 10), argv[4], *Processor);

    fclose(fp);

    return 0;
}
