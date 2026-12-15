#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <iomanip>
#include <string>

using namespace std;

// --- KONFIGURATION ---
// 0 = Nicht-Präemptiv
// 1 = Präemptiv (Quantum)
const int SCHEDULING_TYPE = 0;
const int QUANTUM = 4; // muss >= 4 sein bei Präemption

enum Status
{
    READY,
    BLOCKED,
    FINISHED,
    RUNNING
};

struct Process
{
    int id = -1;
    string name;
    int acc = 0;
    int pc = 0;
    Status status = READY;
    int io_wait = 0;
    int start_time = -1;
    int end_time = -1;
    int runtime = 0;
    vector<string> instructions;

    // Flags für READ/WRITE
    bool pending_write = false;
    bool last_was_read = false;
};

vector<Process> processTable;
queue<int> readyQueue;
queue<int> blockedQueue;

int nextPID = 0;
int takt = 0;
int currentProcessIndex = -1;
int currentQuantumCounter = 0;

static string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    return s.substr(a, b - a + 1);
}

void loadProgram(const string &filename, Process &p)
{
    ifstream file(filename);
    if (!file)
    {
        cerr << "Fehler: Programmdatei '" << filename << "' konnte nicht geöffnet werden.\n";
        exit(1);
    }
    string line;
    while (getline(file, line))
    {
        line = trim(line);
        if (!line.empty())
            p.instructions.push_back(line);
    }
}

void logHeader()
{
    cout << "Takt  PID Prozess    PC   Akk   Blockiert  Befehl\n";
    cout << "----  --- --------   --   ----  ---------  -------\n";
}

string getBlockedListString()
{
    string ids;
    int n = (int)blockedQueue.size();
    for (int i = 0; i < n; ++i)
    {
        int idx = blockedQueue.front();
        blockedQueue.pop();
        if (!ids.empty())
            ids += ",";
        ids += to_string(processTable[idx].id);
        blockedQueue.push(idx);
    }
    return ids.empty() ? "-" : ids;
}

void logTakt(int pid, const string &name, int pc, int acc, const string &cmd)
{
    string blockedStr = getBlockedListString();
    cout << setw(4) << takt << "  "
         << setw(3) << (pid >= 0 ? to_string(pid) : "-") << "  "
         << setw(8) << (name.empty() ? "----" : name) << "  "
         << setw(2) << (pc >= 0 ? to_string(pc) : "--") << "  "
         << setw(5) << (acc >= -9999 ? to_string(acc) : "----") << "  "
         << setw(9) << blockedStr << "  "
         << (cmd.empty() ? "----" : cmd) << endl;
}

void execProcess(const string &filename)
{
    Process p;
    p.id = nextPID++;
    p.name = filename;
    loadProgram(filename, p);
    // Startzeit erst bei erster CPU-Ausführung setzen
    processTable.push_back(p);
    int index = (int)processTable.size() - 1;
    readyQueue.push(index);
}

bool unblockProcesses()
{
    bool somebodyUnblocked = false;
    int n = (int)blockedQueue.size();
    for (int i = 0; i < n; ++i)
    {
        int idx = blockedQueue.front();
        blockedQueue.pop();
        Process &p = processTable[idx];

        if (p.io_wait > 0)
            p.io_wait--;

        if (p.io_wait == 0 && p.status == BLOCKED)
        {
            if (p.last_was_read)
            {
                p.acc = 42;
                p.last_was_read = false;
                logTakt(p.id, p.name, p.pc, p.acc, "READ complete");
            }
            if (p.pending_write)
            {
                p.pending_write = false;
                logTakt(p.id, p.name, p.pc, p.acc, "WRITE complete");
            }
            p.status = READY;
            readyQueue.push(idx);
            somebodyUnblocked = true;
        }
        else
        {
            blockedQueue.push(idx);
        }
    }
    return somebodyUnblocked;
}

void executeInstruction(Process &p)
{
    if (p.pc < 0 || p.pc >= (int)p.instructions.size())
    {
        p.status = FINISHED;
        p.end_time = takt;
        logTakt(p.id, p.name, p.pc, p.acc, "EXIT (Auto)");
        return;
    }

    string line = p.instructions[p.pc];
    stringstream ss(line);
    string cmd, arg;
    ss >> cmd;
    getline(ss, arg);
    arg = trim(arg);
    string fullCmd = arg.empty() ? cmd : (cmd + " " + arg);

    logTakt(p.id, p.name, p.pc, p.acc, fullCmd);

    p.pc++;
    p.runtime++;

    if (cmd == "LOAD")
    {
        p.acc = stoi(arg);
    }
    else if (cmd == "ADD")
    {
        p.acc += stoi(arg);
    }
    else if (cmd == "SUB")
    {
        p.acc -= stoi(arg);
    }
    else if (cmd == "READ")
    {
        p.status = BLOCKED;
        p.io_wait = 4;
        p.last_was_read = true;
    }
    else if (cmd == "WRITE")
    {
        p.status = BLOCKED;
        p.io_wait = 4;
        p.pending_write = true;
    }
    else if (cmd == "EXEC")
    {
        execProcess(arg);
    }
    else if (cmd == "EXIT")
    {
        p.status = FINISHED;
        p.end_time = takt;
    }
    else
    {
        cerr << "Unbekannter Befehl: " << cmd << endl;
        exit(1);
    }
}

void printSummary()
{
    cout << "\nZusammenfassung der Simulation:\n";
    cout << "Scheduling Typ: " << (SCHEDULING_TYPE == 0 ? "Nicht-Praemptiv" : "Praemptiv (Quantum)") << endl;
    cout << "\nProzess    Start     Ende     Verweilzeit    Akkumulator\n";
    cout << "-------    -----     ----     -----------    -----------\n";
    for (const auto &p : processTable)
    {
        cout << setw(10) << p.name
             << setw(10) << p.start_time
             << setw(10) << (p.end_time >= 0 ? p.end_time : takt)
             << setw(15) << p.runtime
             << setw(15) << p.acc << endl;
    }
    cout << "\nSimulierte Takte: " << takt << endl;
}

int main()
{
    if (SCHEDULING_TYPE == 1 && QUANTUM < 4)
    {
        cerr << "Fehler: QUANTUM muss >= 4 sein.\n";
        return 1;
    }

    logHeader();

    Process init;
    init.id = nextPID++;
    init.name = "init";
    loadProgram("init", init);
    processTable.push_back(init);
    readyQueue.push(0);

    while (true)
    {
        if (readyQueue.empty() && blockedQueue.empty() && currentProcessIndex == -1)
        {
            break;
        }

        unblockProcesses();

        if (currentProcessIndex == -1)
        {
            if (!readyQueue.empty())
            {
                currentProcessIndex = readyQueue.front();
                readyQueue.pop();
                currentQuantumCounter = 0;
                if (processTable[currentProcessIndex].start_time == -1)
                    processTable[currentProcessIndex].start_time = takt;
            }
        }
        else
        {
            Process &current = processTable[currentProcessIndex];
            if (current.status == BLOCKED || current.status == FINISHED)
            {
                if (current.status == BLOCKED)
                {
                    blockedQueue.push(currentProcessIndex);
                }
                currentProcessIndex = -1;
                if (!readyQueue.empty())
                {
                    currentProcessIndex = readyQueue.front();
                    readyQueue.pop();
                    currentQuantumCounter = 0;
                    if (processTable[currentProcessIndex].start_time == -1)
                        processTable[currentProcessIndex].start_time = takt;
                }
            }
            else
            {
                bool yieldCPU = false;
                if (SCHEDULING_TYPE == 1)
                {
                    if (currentQuantumCounter >= QUANTUM)
                    {
                        yieldCPU = true;
                    }
                }
                if (yieldCPU)
                {
                    readyQueue.push(currentProcessIndex);
                    if (!readyQueue.empty())
                    {
                        currentProcessIndex = readyQueue.front();
                        readyQueue.pop();
                        if (processTable[currentProcessIndex].start_time == -1)
                            processTable[currentProcessIndex].start_time = takt;
                    }
                    currentQuantumCounter = 0;
                }
            }
        }

        // 3. Ausführen
        if (currentProcessIndex != -1)
        {
            Process &p = processTable[currentProcessIndex];

            // Startzeit bei erster CPU-Nutzung
            if (p.start_time == -1)
                p.start_time = takt;

            executeInstruction(p);
            currentQuantumCounter++;

            // SOFORT in blockedQueue einreihen, wenn blockiert
            if (p.status == BLOCKED)
            {
                blockedQueue.push(currentProcessIndex);
                currentProcessIndex = -1; // CPU freigeben
                currentQuantumCounter = 0;
            }
        }
        else
        {
            logTakt(-1, "", -1, -10000, "----");
        }

        takt++;
    }

    printSummary();
    return 0;
}