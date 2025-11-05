#include<iostream>
#include <string>
#include <cstring>  //strstr, strcasestr
#include <unistd.h>  //getopt
#include <cstdlib>  //environ


extern char **environ; //zugriff auf umgebungsvariablen
int main(int argcount, char *argvector[]){
    bool onlynames = false;
    bool ignorecase = false;
    int opt;
    while ((opt =getopt(argcount,argvector, "ni")) != -1)
    {
        if (opt == 'n') onlynames = true;
        else if(opt == 'i') ignorecase = true;
    }
    if (optind >= argcount){
        std::cerr << "Usage: " << argvector [0] << "[-n] [-i] <pattern \n";
        return 1;
    }
    
    const char *pattern = argvector[optind];

    for(char **env = environ; *env; ++env){
        std::string entry = *env;
        size_t pos = entry.find('=');
        std::string name =entry.substr (0, pos);

        const char *target = onlynames ? name.c_str() : entry.c_str();
        const char *found = ignorecase ? strcasestr (target, pattern) : strstr(target, pattern);

        if(found){

            std::cout << (onlynames ? name :entry) << std::endl;
        }

    }
    
}
