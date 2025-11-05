#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <csignal>
#include <ctime>
#include <climits>
#include <limits>

// signal handling

volatile sig_atomic_t sigint_flag = 0;

void handleSigint(int) { sigint_flag = 1; }


void handleSigchld(int)

{
    int status;
    pid_t pid;

    // Loop to reap all terminated child processes
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        std::cout << "Prozess " << pid << " abgeschlossen" << std::endl;
    }

    // Reinstall signal handler (optional on some systems)
    signal(SIGCHLD, handleSigchld);
}

//rim whitespace
std::string trim(const std::string& in)

{
    size_t s = in.find_first_not_of(" \t\n\r");
    if (s == std::string::npos) return "";
    size_t e = in.find_last_not_of(" \t\n\r");
    return in.substr(s, e - s + 1);
}

// Tokenize line by whitespace
std::vector<std::string> split(const std::string& input)

{
    std::istringstream iss(input);
    std::string token;
    std::vector<std::string> tokens;
    while (iss >> token) tokens.push_back(token);
    return tokens;
}

// pwd (built in)
void PwdCommand()
{
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)))
        std::cout << cwd << std::endl;
    else
        std::perror("microshell: getcwd");
}

// cd (built in)
void CdCommand(const std::vector<std::string>& tokens)
{
    if (tokens.size() < 2)
    {
        std::cerr << "microshell: cd: Zielverzeichnis fehlt" << std::endl;
        return;
    }

    if (chdir(tokens[1].c_str()) != 0)
        perror("microshell: chdir fehlgeschlagen");
}

// echo (built in)
void EchoCommand(const std::vector<std::string>& tokens)
{
    for (size_t i = 1; i < tokens.size(); ++i)
        std::cout << tokens[i] << (i + 1 < tokens.size() ? " " : "");
    std::cout << std::endl;
}

// exit (built in)
bool ExitCommand(std::time_t startTime)
{
    std::string response;
    std::cout << "Wirklich beenden? (j/n) ? " << std::flush;
    std::cin >> response;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    if (response == "ja" || response == "j")
    {
        std::time_t endTime = std::time(nullptr);
        int seconds = static_cast<int>(difftime(endTime, startTime));
        int hours = seconds / 3600;
        int min = (seconds % 3600) / 60;
        int sec = seconds % 60;
        std::cout << "Verlorene Zeit: " << hours << " Stunden, " << min << " Minute, " << sec << " Sekunde\n";
        return true;
    }

    else if (response == "nein" || response == "n")
        return false;
    else
    {
        std::cout << "microshell: ungültige Eingabe " << response << std::endl;
    }
    return false;
}

// externals
void ExecuteExternal(const std::vector<std::string>& tokens, bool isBackground)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        // in child
        std::vector<char*> args;
        for (const auto& s : tokens)
        {
            args.push_back(const_cast<char*>(s.c_str()));
        }

        args.push_back(nullptr);
        execvp(args[0], args.data());
        std::cerr << "microshell: Befehl nicht gefunden: " << tokens[0] << std::endl;
        exit(1);
    }
    else if (pid > 0)
    {
        if (isBackground)
        {
            // print PID immediately, no wait
            std::cout << "[" << pid << "]" << std::endl;
        }
        else
        {
            // Foreground: wait for child to finish
            waitpid(pid, nullptr, 0);
        }
    }
    else
    {
        perror("microshell: fork fehlgeschlagen");
    }
}

int main()
{
    //run time measurement
    std::time_t startTime = std::time(nullptr);

    // Signal setup: catch Ctrl-C
    struct sigaction saction {};
    saction.sa_handler = handleSigint;
    sigemptyset(&saction.sa_mask);
    saction.sa_flags = 0;
    sigaction(SIGINT, &saction, nullptr);

    // catching Sigchild for cleaning up zombies
    struct sigaction saction_child {};
    saction_child.sa_handler = handleSigchld;
    sigemptyset(&saction_child.sa_mask);
    saction_child.sa_flags = SA_RESTART; // restarting interrupted
    sigaction(SIGCHLD, &saction_child, nullptr);

    // Main loop
    while (true)
    {
        // "current_dir > "
        char cwd[PATH_MAX];
        getcwd(cwd, sizeof(cwd));
        std::cout << cwd << " > " << std::flush;

        // Ctrl-C ===
        if (sigint_flag)
        {
            std::cout << std::endl;
            if (ExitCommand(startTime)) break;
            sigint_flag = 0;
            continue;
        }

        // === Read user input ===
        std::string line;
        if (!std::getline(std::cin, line))
        {
            if (!std::getline(std::cin, line))
                {
                if (sigint_flag)
                {
                    std::cin.clear();
                    continue;
                }
                break;
            }
        }
        auto tokens = split(trim(line));
        if (tokens.empty()) continue;

        // Check for background process request (ends with "&")
        bool background = false;
        if (tokens.back() == "&")
        {
            background = true;
            tokens.pop_back(); // Remove "&"
            if (tokens.empty()) continue; // no command after &
        }

        // Can't use switch case on strings
        const std::string& cmd = tokens[0];
        if (cmd == "exit")
        {
            if (ExitCommand(startTime)) break;
        }
        else if (cmd == "cd")
        {
            CdCommand(tokens);
        }
        else if (cmd == "pwd")
        {
            PwdCommand();
        }
        else if (cmd == "echo")
        {
            EchoCommand(tokens);
        }
        else
        {
            ExecuteExternal(tokens, background);
        }
    }
    return 0;
} 