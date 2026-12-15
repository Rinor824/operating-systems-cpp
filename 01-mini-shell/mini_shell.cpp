#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
#include <csignal>
#include <ctime>
#include <climits>
#include <limits>

volatile sig_atomic_t ctrlC_pressed = 0;

void sigintHandler(int) { ctrlC_pressed = 1; }

void sigchldHandler(int) {
    int status;
    while (waitpid(-1, &status, WNOHANG) > 0)
        std::cout << "Kindprozess beendet\n";
    signal(SIGCHLD, sigchldHandler);
}

std::string strip(const std::string &s) {
    auto start = s.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

std::vector<std::string> tokenize(const std::string &s) {
    std::istringstream ss(s);
    std::vector<std::string> res;
    for (std::string tok; ss >> tok;) res.push_back(tok);
    return res;
}

void printCurrentDir() {
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd))) std::cout << cwd << "\n";
    else perror("getcwd fehlgeschlagen");
}

void changeDir(const std::vector<std::string> &args) {
    if (args.size() < 2) { std::cerr << "Kein Zielverzeichnis angegeben\n"; return; }
    if (chdir(args[1].c_str()) != 0) perror("chdir fehlgeschlagen");
}

void echoArgs(const std::vector<std::string> &args) {
    for (size_t i = 1; i < args.size(); ++i)
        std::cout << args[i] << (i+1<args.size() ? " " : "");
    std::cout << "\n";
}

bool exitShell(std::time_t startTime) {
    std::string ans;
    std::cout << "Shell wirklich beenden? (j/n) " << std::flush;
    std::cin >> ans;
    
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    if (ans == "j" || ans == "ja") {
        int sec = static_cast<int>(difftime(std::time(nullptr), startTime));
        std::cout << "Laufzeit: " << sec/3600 << "h " << (sec%3600)/60 << "m " << sec%60 << "s\n";
        return true;
    }
    if (ans == "n" || ans == "nein") return false;
    std::cout << "Ungültige Eingabe\n";
    return false;
}

void runExternal(const std::vector<std::string> &args, bool bg) {
    pid_t pid = fork();
    if (pid == 0) {
        std::vector<char*> execArgs;
        
        for (const auto &a : args) execArgs.push_back(const_cast<char*>(a.c_str()));
        execArgs.push_back(nullptr);
        execvp(execArgs[0], execArgs.data());
        std::cerr << "Befehl nicht gefunden: " << args[0] << "\n";
        exit(1);
    } else if (pid > 0) {
        if (bg) std::cout << "[" << pid << "]\n";
        else waitpid(pid, nullptr, 0);
    } else perror("fork fehlgeschlagen");
}

int main() {
    std::time_t startTime = std::time(nullptr);

    struct sigaction sa{};
    sa.sa_handler = sigintHandler;
    sigemptyset(&sa.sa_mask);
   
    sa.sa_flags = 0; 
    sigaction(SIGINT, &sa, nullptr);

    struct sigaction saChild{};
    saChild.sa_handler = sigchldHandler;
    sigemptyset(&saChild.sa_mask);
    saChild.sa_flags = SA_RESTART; 
    sigaction(SIGCHLD, &saChild, nullptr);

    while (true) {
        char cwd[PATH_MAX];
        getcwd(cwd, sizeof(cwd));
        std::cout << cwd << " > " << std::flush;

        if (ctrlC_pressed) {
            std::cout << "\n";
            if (exitShell(startTime)) break;
            ctrlC_pressed = 0;
            
            continue; 
        }

        std::string inputLine;
        if (!std::getline(std::cin, inputLine)) {
            
            if (ctrlC_pressed) {
                
                std::cin.clear(); 
                continue;         
            }
            
            std::cout << std::endl; 
            break; 
        }

        auto args = tokenize(strip(inputLine));
        if (args.empty()) continue;

        bool background = false;
        if (args.back() == "&") { background = true; args.pop_back(); if (args.empty()) continue; }

        const std::string &cmd = args[0];
        if (cmd == "exit") { if (exitShell(startTime)) break; }
        else if (cmd == "cd") changeDir(args);
        else if (cmd == "pwd") printCurrentDir();
        else if (cmd == "echo") echoArgs(args);
        else runExternal(args, background);
    }
    return 0;
}
