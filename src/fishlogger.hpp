/* The main header of FishLogger project. */

#pragma once

#include <iostream>
#include <queue>
#include <fstream>
#include <thread>
#include <mutex>
#include <chrono>
#include "fmt/core.h"

namespace FishLogger {
    using namespace std;
    using namespace chrono;


    class Logger {
    private:

        /* Queue with mutex lock. */
        class MsgQueue {
        private:
            queue<string> q;
            mutex mtx; // Mutex lock.
        public:
            void push(string& msg) {
                /* Push a log. */
                lock_guard<mutex> lock(mtx);  // lock it.
                q.push(msg);
            }
            bool pop(string& out) {
                /* Pop an log. */
                lock_guard<mutex> lock(mtx);
                if (q.empty()) return false;
                out = static_cast<string>(q.front());
                q.pop();
                return true;
            }
            bool empty() {
                /* Return whether it is empty. */
                lock_guard<mutex> lock(mtx);
                return q.empty();
            }
        }; // class MsgQueue

        MsgQueue q;
        ofstream file;
        thread writer; // The backend log writer.
        bool stopFlag=false;

        void write() {
            /*
             * The loop of writing log to the target file. 
             * Use a dedicated thread to write files.
             */
            while (!stopFlag || !q.empty()) {
                string msg;
                if (q.pop(msg)) {
                    file << msg << endl;
                    file.flush(); // Write it down immediately.
                } else {
                    /* Wait when no message. */
                    this_thread::sleep_for(chrono::milliseconds(10));
                }
            }
        }
    public:
        /* Constructor. */
        Logger(string&& filename) {
            /* Open the file and start up the log writer. */
            file.open(filename);
            writer = thread(&Logger::write, this);
        }

        /* Destructor. */
        ~Logger() {
            stopFlag = true;
            /*
             * First, check if the thread can wait.
             * If it can wait, wait for it to finish 
             * running before continuing down.
             */
            if (writer.joinable()) writer.join();
            file.close();
        }

        template<class... Args>
        void log(string&& msg, Args&&... args) {
            /* !!The main log function logic. */
            
            
            // Pass parameters directly to fmt::format()
            string msg = fmt::format(
                move(msg), forward<Args>(args)...
            );

            q.push(msg); // Enqueue
        }
        
    }; // class Logger

} // namespace FishLogger
