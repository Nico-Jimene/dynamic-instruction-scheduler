#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "pipeline.h"
#include <vector>
#include <algorithm>
#include <iostream>
#include <functional>

bool processor::Advance_Cycle()
{
    simulatorCycle += 1;

    if (simulatorCycle == 7237)
    {
        int x = 5;
    }

    bool robClear = false;

    if (endofFile && currFetch->instructionBundle.empty() && currDecode->instructionBundle.empty() &&
        currRename->instructionBundle.empty() && currRegRead->instructionBundle.empty() &&
        currDispatch->instructionBundle.empty() && IQ.empty() && execute_list.empty() &&
        currWriteBack->instructionBundle.empty() && currRetire->instructionBundle.empty() && currROBSize == 0)
    {
        int x = 5;
        return false;
    }

    return true;
}

void processor::retire()
{

    for (int j = 0; j < currRetire->instructionBundle.size(); j++)
    {
        ROB[currRetire->instructionBundle[j].dstROBTAG].instr.RTBegin = simulatorCycle;
    }

    for (int i = 0; i < Width; i++)
    {

        if (ROB[head].ready)
        {
            if (simulatorCycle == 19)
            {
                int x = 5;
            }

            ROB[head].instr.RTEnd = simulatorCycle + 1;

            int IS_output = 0;

            if (retired < 10000)
            {

                // printf("%d fu{%d} src{%d,%d} dst{%d} FE{%d,%d} DE{%d,%d} RN{%d,%d} RR{%d,%d} DI{%d,%d} IS{%d,%d} EX{%d,%d} WB{%d,%d} RT{%d,%d}\n", retired, ROB[head].instr.op, ROB[head].instr.src1, ROB[head].instr.src2, ROB[head].instr.dst,
                //        ROB[head].instr.FEBegin, ROB[head].instr.DEBegin - ROB[head].instr.FEBegin, ROB[head].instr.DEBegin, ROB[head].instr.RNBegin - ROB[head].instr.DEBegin, ROB[head].instr.RNBegin, ROB[head].instr.RRBegin - ROB[head].instr.RNBegin, ROB[head].instr.RRBegin, ROB[head].instr.DIBegin - ROB[head].instr.RRBegin, ROB[head].instr.DIBegin,
                //        ROB[head].instr.ISBegin - ROB[head].instr.DIBegin, ROB[head].instr.ISBegin, ROB[head].instr.EXBegin - ROB[head].instr.ISBegin, ROB[head].instr.EXBegin, ROB[head].instr.WBBegin - ROB[head].instr.EXBegin, ROB[head].instr.WBBegin, 1, ROB[head].instr.RTBegin, ROB[head].instr.RTEnd - ROB[head].instr.RTBegin);
            }

            if (ROB[head].instr.dst != -1 && RMT[ROB[head].instr.dst].valid && RMT[ROB[head].instr.dst].robTag == head)
            {
                RMT[ROB[head].instr.dst].valid = 0;
                RMT[ROB[head].instr.dst].robTag = -1;
            }

            retired += 1;

            head++;
            if (head == robSize)
            {
                head = 0;
            }
            currROBSize--;

            if (currROBSize < 0)
            {
                currROBSize = 0;
            }
        }
        else
        {
            break;
        }
    }

    currRetire->instructionBundle.clear();
}

void processor::writeback()
{

    for (int i = 0; i < currWriteBack->instructionBundle.size(); i++)
    {
        currWriteBack->instructionBundle[i].WBBegin = simulatorCycle;
        ROB[currWriteBack->instructionBundle[i].dstROBTAG].instr = currWriteBack->instructionBundle[i];
        ROB[currWriteBack->instructionBundle[i].dstROBTAG].ready = true;
    }

    currRetire->instructionBundle = std::move(currWriteBack->instructionBundle);
    currWriteBack->instructionBundle.clear();
}

void processor::execute()
{
    if (!execute_list.empty())
    {

        for (auto &v : execute_list)
        {
            if (!v.alreadySeenEX)
            {

                v.EXBegin = simulatorCycle;

                v.EXEnd = v.EXBegin + v.EX_TIME_LATENCY;

                v.alreadySeenEX = true;
            }
        }
        bool addedValues = false;

        for (auto v = execute_list.begin(); v != execute_list.end();)
        {

            if (v->executionLatency == 0)
            {

                currExecute->instructionBundle.push_back(*v);
                addedValues = true;

                for (auto &v2 : currRegRead->instructionBundle)
                {
                    if (v->dstROBTAG == v2.src1ROBTAG)
                    {
                        v2.src1_rdy = true;
                    }

                    if (v->dstROBTAG == v2.src2ROBTAG)
                    {
                        v2.src2_rdy = true;
                    }
                }

                for (auto &v3 : currDispatch->instructionBundle)
                {
                    if (v->dstROBTAG == v3.src1ROBTAG)
                    {
                        v3.src1_rdy = true;
                    }

                    if (v->dstROBTAG == v3.src2ROBTAG)
                    {
                        v3.src2_rdy = true;
                    }
                }

                for (auto &v4 : IQ)
                {
                    if (v->dstROBTAG == v4.second.src1ROBTAG)
                    {
                        v4.second.src1_rdy = true;
                    }

                    if (v->dstROBTAG == v4.second.src2ROBTAG)
                    {
                        v4.second.src2_rdy = true;
                    }
                }

                v = execute_list.erase(v);
            }
            else
            {
                v->executionLatency--;
                v++;
            }
        }

        currWriteBack->instructionBundle = std::move(currExecute->instructionBundle);
        currExecute->instructionBundle.clear();
    }
}

void processor::issue()
{
    if (!IQ.empty())
    {
        int totalIssueAmount = 0;

        for (auto &v : IQ)
        {
            if (!v.second.alreadySeenIS)
            {
                v.second.ISBegin = simulatorCycle;

                v.second.alreadySeenIS = true;
            }
        }

        for (auto v = IQ.begin(); v != IQ.end();)
        {

            if (v->second.src1_rdy && v->second.src2_rdy && (totalIssueAmount < Width))
            {

                if (v->second.op == 0)
                {
                    v->second.EX_TIME_LATENCY = 0;
                    v->second.executionLatency = 0;
                }
                else if (v->second.op == 1)
                {
                    v->second.EX_TIME_LATENCY = 1;
                    v->second.executionLatency = 1;
                }
                else if (v->second.op == 2)
                {
                    v->second.EX_TIME_LATENCY = 4;
                    v->second.executionLatency = 4;
                }
                v->second.ISEnd = simulatorCycle;

                execute_list.push_back(v->second);

                v = IQ.erase(v);
                currIQSize--;
                totalIssueAmount++;
            }
            else
            {
                v++;
            }
        }
    }
}

void processor::dispatch()
{
    if (!currDispatch->instructionBundle.empty())
    {

        for (auto &v : currDispatch->instructionBundle)
        {
            if (!v.alreadySeenDI)
            {
                v.DIBegin = simulatorCycle;
                v.alreadySeenDI = true;
            }
        }

        if ((iqSize - currIQSize) >= currDispatch->instructionBundle.size())
        {

            for (int i = 0; i < currDispatch->instructionBundle.size(); i++)
            {
                IQ[currDispatch->instructionBundle[i].instructionAge] = currDispatch->instructionBundle[i];
                currIQSize++;
            }
            currDispatch->instructionBundle.clear();
        }
    }
}
void processor::regRead()
{

    for (auto &v : currRegRead->instructionBundle)
    {
        if (!v.alreadySeenRR)
        {
            v.RRBegin = simulatorCycle;
            v.alreadySeenRR = true;
        }
    }
    if (!currRegRead->instructionBundle.empty() && currDispatch->instructionBundle.empty())
    {

        for (int z = 0; z < currRegRead->instructionBundle.size(); z++)
        {

            if (currRegRead->instructionBundle[z].src1ROBTAG >= 0 && currRegRead->instructionBundle[z].src1ROBTAG < robSize)
            {

                if (currRegRead->instructionBundle[z].src1_rdy)
                {
                    currRegRead->instructionBundle[z].src1_rdy;
                }
                else if (ROB[currRegRead->instructionBundle[z].src1ROBTAG].ready)
                {
                    currRegRead->instructionBundle[z].src1_rdy = true;
                }
            }
            else
            {
                currRegRead->instructionBundle[z].src1_rdy = true;
            }

            if (currRegRead->instructionBundle[z].src2ROBTAG >= 0 && currRegRead->instructionBundle[z].src2ROBTAG < robSize)
            {

                if (currRegRead->instructionBundle[z].src2_rdy)
                {
                    currRegRead->instructionBundle[z].src2_rdy;
                }
                else if (ROB[currRegRead->instructionBundle[z].src2ROBTAG].ready)
                {
                    currRegRead->instructionBundle[z].src2_rdy = true;
                }
            }
            else
            {
                currRegRead->instructionBundle[z].src2_rdy = true;
            }
        }

        currDispatch->instructionBundle = std::move(currRegRead->instructionBundle);
        currRegRead->instructionBundle.clear();
    }
}

void processor::rename()
{

    for (auto &v : currRename->instructionBundle)
    {
        if (!v.alreadySeenRN)
        {
            v.RNBegin = simulatorCycle;
            v.alreadySeenRN = true;
        }
    }
    if (!currRename->instructionBundle.empty() && currRegRead->instructionBundle.empty())
    {

        if (currROBSize + currRename->instructionBundle.size() <= robSize)
        {

            for (int i = 0; i < currRename->instructionBundle.size(); i++)
            {

                currRename->instructionBundle[i].dstROBTAG = tail;
                ROB[tail].instr = currRename->instructionBundle[i];
                ROB[tail].ready = false;
                ROB[tail].robTag = tail;

                currROBSize++;

                if (RMT[currRename->instructionBundle[i].src1].valid && currRename->instructionBundle[i].src1 != -1)
                {
                    currRename->instructionBundle[i].src1ROBTAG = RMT[currRename->instructionBundle[i].src1].robTag;
                }
                else
                {
                    currRename->instructionBundle[i].src1_rdy = true;
                }

                if (RMT[currRename->instructionBundle[i].src2].valid && currRename->instructionBundle[i].src2 != -1)
                {
                    currRename->instructionBundle[i].src2ROBTAG = RMT[currRename->instructionBundle[i].src2].robTag;
                }
                else
                {
                    currRename->instructionBundle[i].src2_rdy = true;
                }

                if (currRename->instructionBundle[i].dst != -1)
                {
                    RMT[currRename->instructionBundle[i].dst].robTag = tail;
                    RMT[currRename->instructionBundle[i].dst].valid = true;
                }

                ROB[tail].instr = currRename->instructionBundle[i];

                tail += 1;
                if (tail == robSize)
                {
                    tail = 0;
                }
            }

            currRegRead->instructionBundle = std::move(currRename->instructionBundle);
            currRename->instructionBundle.clear();
        }
    }
}

void processor::decode()
{

    if (!currDecode->instructionBundle.empty())
    {
        for (auto &v : currDecode->instructionBundle)
        {
            if (!v.alreadySeenDE)
            {
                v.DEBegin = simulatorCycle;
                v.alreadySeenDE = true;
            }
        }

        if (currRename->instructionBundle.empty())
        {

            currRename->instructionBundle = std::move(currDecode->instructionBundle);
            currDecode->instructionBundle.clear();
        }
    }
}

void processor::fetch(FILE *fp)
{
    std::deque<instructions> instrBundle;
    int currPos = ftell(fp);
    char newline;

    if (currDecode->instructionBundle.empty())
    {

        for (int i = 0; i < Width; i++)
        {
            instructions instr;
            int instrLeft = fscanf(fp, "%lx %d %d %d %d", &instr.pc, &instr.op, &instr.dst, &instr.src1, &instr.src2);

            if (instrLeft == EOF)
            {
                endofFile = true;
                break;
            }

            instr.FEBegin = simulatorCycle;
            totalInstrAge++;
            instr.instructionAge = totalInstrAge;
            instrBundle.push_back(instr);
        }
        currFetch->instructionBundle = instrBundle;

        currDecode->instructionBundle = std::move(currFetch->instructionBundle);
        currFetch->instructionBundle.clear();
    }
}
