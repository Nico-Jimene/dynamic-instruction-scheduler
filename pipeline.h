#ifndef SIM_PROC_H
#define SIM_PROC_H
#include <map>
#include <deque>
#include <iostream>
#include <cstdint>
#include <functional>

typedef struct RMTStruct
{
    bool valid;
    int robTag;
} RMTStruct;

typedef struct instructions
{
    int op;
    int src1;
    int src2;
    int dst;
    int valid;

    int dstROBTAG;
    int src1ROBTAG;
    int src2ROBTAG;

    bool src1_rdy = 0;
    bool src2_rdy = 0;
    uint64_t pc;
    int instructionAge = 0;
    int currentCycle;

    int FEBegin;
    int FEEnd;

    int DEBegin;
    bool alreadySeenDE = false;
    int DEEnd;

    int RNBegin;
    bool alreadySeenRN = false;
    int RNEnd;

    int RRBegin;
    bool alreadySeenRR = false;
    int RREnd;

    int DIBegin;
    bool alreadySeenDI = false;
    int DIEnd;

    int ISBegin = 0;
    bool alreadySeenIS = false;
    int ISEnd;

    int EXBegin = 0;
    bool alreadySeenEX = false;
    bool EXSEEN = false;
    int EXEnd;

    int WBBegin;
    int WBEnd;

    int RTBegin;
    int RTEnd;

    int executionLatency;
    int EX_TIME_LATENCY;

} instructions;
typedef struct ROBNode
{
    instructions instr;
    bool ready;
    int robTag;

} ROBNode;

class processor
{
    typedef struct Node
    {
        std::deque<instructions> instructionBundle;
        struct Node *next;

        Node() : next(nullptr) {};

    } _Pipeline;

public:
    processor(unsigned long int robSizeVal)
    {
        currFetch->next = currDecode;
        currDecode->next = currRename;
        currRename->next = currRegRead;
        currRegRead->next = currDispatch;
        currDispatch->next = currIssue;
        currIssue->next = currExecute;
        currExecute->next = currWriteBack;
        currWriteBack->next = currRetire;
        currRetire->next = nullptr;

        for (int i = 0; i < 67; i++)
        {
            RMT[i];
        }
        robSize = robSizeVal;
        for (int j = 0; j < robSize; j++)
        {
            ROBNode robVal;
            robVal.ready = false;
            ROB.push_back(robVal);
        }
    }
    ~processor()
    {
        delete currFetch;
        delete currDecode;
        delete currRename;
        delete currRegRead;
        delete currDispatch;
        delete currIssue;
        delete currExecute;
        delete currWriteBack;
        delete currRetire;
    }

    static bool comparatorInstructions(const instructions &val, const instructions &val2);
    bool Advance_Cycle();

    void retire();
    void writeback();
    void execute();
    void issue();
    void dispatch();
    void regRead();
    void rename();
    void decode();
    void fetch(FILE *fp);

    int getRetiredCycle()
    {
        return retired;
    }

    int getSimCycle()
    {
        return simulatorCycle;
    }

    void setROBSize(unsigned long int rob)
    {
        robSize = rob;
    }

    void setIQsize(unsigned long int iq)
    {
        iqSize = iq;
    }

    void setWidth(unsigned long int w)
    {
        Width = w;
    }
    int finished;

private:
    std::deque<instructions> execute_list;
    std::map<int, instructions> IQ;
    std::map<int, RMTStruct> RMT;
    std::deque<ROBNode> ROB;

    int head = 0;
    int tail = 0;

    unsigned long int Width;
    unsigned long int robSize;
    unsigned long int iqSize;
    int currIQSize = 0;
    int currROBSize = 0;

    _Pipeline *currFetch = new Node();
    _Pipeline *currDecode = new Node();
    _Pipeline *currRename = new Node();
    _Pipeline *currRegRead = new Node();
    _Pipeline *currDispatch = new Node();
    _Pipeline *currIssue = new Node();
    _Pipeline *currExecute = new Node();
    _Pipeline *currWriteBack = new Node();
    _Pipeline *currRetire = new Node();

    bool fetchEmpty;
    bool decodeEmpty;
    bool renameEmpty;
    bool regReadEmpty;
    bool dispatchEmpty;
    bool issueEmpty;
    bool executeEmpty;
    bool writebackEmpty;
    bool retureEmpty;
    bool endofFile;
    int retired = 0;

    int totalInstrAge = 0;
    int simulatorCycle = 0;
};
#endif
