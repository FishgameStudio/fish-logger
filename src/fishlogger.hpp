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

        string getCurrentTime() {
            auto now = system_clock::now();
            time_t now_time = system_clock::to_time_t(now);
            char buf[100];
            strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now_time));
            return buf;
        }
        
        enum class LogType {
            _VERBOSE_=0, _DEBUG_=1, _INFO_=2, _WARNING_=3, _ERROR_=4, _FATAL_=5
        };

        /* Log colors */
        #define ANSI_DEFAULT      "\033[0m"
        #define ANSI_RED          "\033[31m"
        #define ANSI_YELLOW       "\033[33m"
        #define ANSI_PURPLE       "\033[35m"
        #define ANSI_BOLD_RED     "\033[1;31m"
        #define ANSI_BRIGHT_WHITE  "\033[1;37m"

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
        
        inline static LogType minimum_log_type = LogType::_DEBUG_;

        /* !!The main log function logic. */
        template<class... Args>
        void info(string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_INFO_) return;
            
            string time = getCurrentTime();

            // Pass parameters directly to fmt::format()
            string log = format(
                "[{}] [info] [{}:{}, tid: {}] : {}", 
                time, __FILE__, __LINE__, this_thread::get_id(), 
                fmt::format(
                    std::move(msg), std::forward<Args>(args)...
                )
            ); 
            
            q.push(log); // Enqueue
        }
        template<class... Args>
        void verbose(string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_VERBOSE_) return;
            
            string time = getCurrentTime();

            // Pass parameters directly to fmt::format()
            string log = format(
                "[{}] [verbose] [{}:{}, tid: {}] : {}", 
                time, ANSI_PURPLE, ANSI_DEFAULT, 
                __FILE__, __LINE__, this_thread::get_id(), 
                fmt::format(
                    std::move(msg), std::forward<Args>(args)...
                )
            ); 
            
            q.push(log); // Enqueue
        }
        template<class... Args>
        void debug(string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_DEBUG_) return;
            
            string time = getCurrentTime();
            string log = format(
                "[{}] {}[deubg]{} [{}:{}, tid: {}] : {}", 
                time, ANSI_BRIGHT_WHITE, ANSI_DEFAULT, 
                __FILE__, __LINE__, this_thread::get_id(), 
                fmt::format(
                    std::move(msg), std::forward<Args>(args)...
                )
            ); 
            
            q.push(log); // Enqueue
        }
        template<class... Args>
        void warning(string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_WARNING_) return;
            
            string time = getCurrentTime();
            string log = format(
                "[{}] {}[warning]{} [{}:{}, tid: {}] : {}", 
                time, ANSI_YELLOW, ANSI_DEFAULT, 
                __FILE__, __LINE__, this_thread::get_id(), 
                fmt::format(
                    std::move(msg), std::forward<Args>(args)...
                )
            ); 
            
            q.push(log); // Enqueue
        }
        template<class... Args>
        void error(string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_ERROR_) return;
            string time = getCurrentTime();
            string log = format(
                "[{}] {}[error]{} [{}:{}, tid: {}] : {}", 
                time, ANSI_RED, ANSI_DEFAULT, 
                __FILE__, __LINE__, this_thread::get_id(), 
                fmt::format(
                    std::move(msg), std::forward<Args>(args)...
                )
            ); 
            
            q.push(log); // Enqueue
        }
        template<class... Args>
        void fatal(string&& msg, Args&&... args) {
            string time = getCurrentTime();
            string log = format(
                "[{}] {}[fatal error]{} [{}:{}, tid: {}] : {}", 
                time, ANSI_BOLD_RED, ANSI_DEFAULT, 
                __FILE__, __LINE__, this_thread::get_id(), 
                fmt::format(
                    std::move(msg), std::forward<Args>(args)...
                )
            ); 
            
            q.push(log); // Enqueue
        }

        
    }; // class Logger

} // namespace FishLogger
