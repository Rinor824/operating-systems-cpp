#include <iostream>         // for std::cin, cerr, cout ...
#include <thread>           // for std::this_thread
#include <chrono>           // for std::chrono...
#include <cassert>      // for assert()
#include <shared_mutex>
#include <mutex>

#include "utilities.h"
#include "database.h"
#include "reader-writer-threads.h"

extern bool verbose; // allocated in reader_writer.cpp

// ******** reader & writer threads ********
std::shared_mutex db_mutex;

// The worker thread
void readerwriter( int workerID, double percentReader, int numSeconds ) {

    assert( (0.0 <= percentReader) && (percentReader <= 1.0));

    // In this version, each thread is either a reader thread or a worker thread.
    // The decision is made only once per thread.
    // Move (or copy) the next line inside the while loop (below) to produce
    // a different model, where there is only one kind of thread, and each operation is
    // either a read or a write (randomly, with a certan probability).
    bool reader = ( randomPercent() < percentReader );

    if (verbose) std::cout << "Worker " << workerID
                           << ( reader ? " READER " : " WRITER ")
                           << " starting..." << std::endl;

    int tests = 0;
    int reads = 0;
    int writes = 0;
    auto startTime = std::chrono::steady_clock::now();
    std::chrono::seconds maxTime( numSeconds );
    while ( ( std::chrono::steady_clock::now() - startTime ) < maxTime ) {

        bool result;

        if ( reader ) {
            // === KRITISCHER BEREICH READER START ===
            // shared_lock erlaubt mehreren Readern gleichzeitig Zugriff
            std::shared_lock<std::shared_mutex> lock(db_mutex);
            result = theDatabase.read( workerID );
            // lock wird automatisch freigegeben, wenn der Scope endet (RAII)
            // === KRITISCHER BEREICH ENDE ===
            ++reads;
        } else // if writer
        {
            // === KRITISCHER BEREICH WRITER START ===
            // unique_lock sperrt alle anderen (Reader und Writer) aus
            std::unique_lock<std::shared_mutex> lock(db_mutex);
            result = theDatabase.write( workerID );
            // lock wird automatisch freigegeben
            // === KRITISCHER BEREICH ENDE ===
            ++writes;
        }; // end if writer
        ++tests;

        // NON-CRITICAL AREAD
        // Sleep a while...
        int numMilliSeconds2sleep = randomInt( 2 ); // = 0 or 1 millisecods
        std::chrono::milliseconds randomMilliseconds( numMilliSeconds2sleep );
        if (verbose) std::cout << "WORKER " << workerID
                               << ( reader ? " READER " : " WRITER ")
                               << " finished test " << tests
                               << ", result = " << result
                               << ", sleeping " << numMilliSeconds2sleep
                               << " milliseconds " << std::endl;
        std::this_thread::sleep_for ( randomMilliseconds );

    } // repeat until time used is up

    if (verbose) std::cout << "WORKER " << workerID
                          << " finished. Returning after " << tests << " tests, "
                          << reads << " reads and "
                          << writes << " writes."
                          << std::endl;

} // end worker function
