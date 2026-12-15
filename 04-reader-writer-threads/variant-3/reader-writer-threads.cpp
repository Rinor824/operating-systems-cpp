#include <iostream>
#include <thread>
#include <chrono>
#include <cassert>
#include <mutex> 

#include "utilities.h"
#include "database.h"
#include "reader-writer-threads.h"

extern bool verbose;

// GLOBALE VARIABLEN FÜR LÖSUNG 2 (FAIR / WRITER PRIORITY)
std::mutex db_mutex;      // Schützt die Datenbank (Resource)
std::mutex count_mutex;   // Schützt die Variable read_count
std::mutex turnstile;     // Das Drehkreuz für Fairness
int read_count = 0;       

void readerwriter( int workerID, double percentReader, int numSeconds ) {

    // Entscheidung: Bin ich Reader oder Writer?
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
            // === READER (FAIR) ===
            
            // 1. DREHKREUZ
            // Wir gehen kurz rein und sofort wieder raus.
            // Wenn ein Writer das Drehkreuz hält, müssen wir hier warten.
            turnstile.lock();
            turnstile.unlock();

            // 2. ANMELDEN (Wie bei Lösung 1)
            count_mutex.lock();
            read_count++;
            if (read_count == 1) {
                db_mutex.lock(); // Der erste Reader sperrt die DB
            }
            count_mutex.unlock();

            // 3. LESEN
            result = theDatabase.read( workerID );

            // 4. ABMELDEN
            count_mutex.lock();
            read_count--;
            if (read_count == 0) {
                db_mutex.unlock(); // Der letzte Reader gibt die DB frei
            }
            count_mutex.unlock();

            ++reads;

        } else { // Writer
            // === WRITER (FAIR) ===
            
            // 1. DREHKREUZ SPERREN
            // Sobald wir das haben, dürfen sich KEINE NEUEN Reader mehr anmelden.
            turnstile.lock();

            // 2. DATENBANK SPERREN
            // Wir warten, bis die Reader, die schon drin sind, fertig sind.
            db_mutex.lock();

            // 3. SCHREIBEN
            result = theDatabase.write( workerID );

            // 4. FREIGEBEN (Reihenfolge ist wichtig!)
            db_mutex.unlock();
            turnstile.unlock(); // Jetzt dürfen neue Reader wieder kommen

            ++writes;
        }
        
        ++tests;

        // Schlafen (außerhalb des kritischen Bereichs)
        std::this_thread::sleep_for ( std::chrono::milliseconds( randomInt( 2 ) ) );

    } // while loop

    if (verbose) std::cout << "WORKER " << workerID << " finished." << std::endl;
}
