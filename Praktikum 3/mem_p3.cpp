#include <iostream>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

int main(int argc, char** argv) {
    // Standard: unendlich bis OOM.
    long target_mib = -1;

    const size_t mib = 1024 * 1024;
    const size_t page = 4096;           
    std::vector<char*> blocks;

    long allocated = 0;

    while (target_mib < 0 ) {
        char* p = (char*) std::malloc(mib);
        if (!p) {
            std::cerr << "malloc failed at " << allocated << " MiB\n";
            return 2;
        }

        // in jede Page schreiben, damit RAM wirklich belegt wird
        for (size_t i = 0; i < mib; i += page) {
            p[i] = 42;
        }

        blocks.push_back(p);
        allocated++;

        std::cout << "Allocated and touched " << allocated << " MiB\n";
        std::cout.flush();

    }

    return 0;
}