/*
 * The main header of FishLogger project.
 * Version: v0.2
 * License: Apache License 2.0
 * Copyright by:
 *     Fishgame Studio 2026
 */

#pragma once

#include <iostream>
#include <queue>
#include <fstream>
#include <thread>
#include <memory>
#include <mutex>
#include <chrono>
#include <atomic>
#include <filesystem>
#define FMT_HEADER_ONLY
#include "fmt/core.h"
#include "fmt/format.h"


namespace FishLogger {
    using namespace std;
    using namespace chrono;
    using namespace fmt;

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
        string target_filename;
        atomic<bool> stopFlag{false};

        void write() {
            /*
             * The loop of writing log to the target file. 
             * Use a dedicated thread to write files.
             */
            while (!stopFlag || !q.empty()) {
                string msg;
                if (q.pop(msg)) {
                    if (output_to_console) cout << msg << endl;

                    
                    /* Filter out ANSI color escape char. */
                    string clean_msg;
                    bool skip_ansi = false;
                    for (char c : msg) {
                        if (c == '\x1b') skip_ansi = true;  // Start ANSI escaping.
                        if (skip_ansi && (c == 'm')) { skip_ansi = false; continue; } // End.
                        if (!skip_ansi) clean_msg += c;
                    }
                    if (file.is_open()) {
                        file << clean_msg << endl;
                        file.flush(); // Write it down immediately.
                    } else {
                        cerr << "File open fail: " << target_filename << endl;
                    }
                } else {
                    /* Wait when no message. */
                    this_thread::sleep_for(milliseconds(10));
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
        string getCurrentTimeCompactly() {
            auto now = system_clock::now();
            time_t now_time = system_clock::to_time_t(now);
            char buf[32];
            // remove '-'
            strftime(buf, sizeof(buf), "%Y%m%d%H%M%S", localtime(&now_time));
            return buf;
        }

        size_t getFileSize() {
            /* Byte count of the target file. */
            try {
                size_t size = filesystem::file_size(target_filename);
                return size; // NOTE: Byte! Not KiloByte! Not MegaByte!
            } catch (...) {
                return 0;
            }
        }
        bool fileExists(const string& file) {
            return filesystem::exists(file) && filesystem::is_regular_file(file);
        }

        string generate_new_filename() {
            if (getFileSize() >= (max_file_size_mb * 1024 * 1024)) {
                /* Set target_filename to another file. */
                
                string file_ext, file_stem;
                // Get extension(HAS DOT!) and stem.
                file_ext = filesystem::path(target_filename).extension().string();
                file_stem = filesystem::path(target_filename).stem().string();
                string new_name = 
                    file_stem + "_" + getCurrentTimeCompactly()
                    + file_ext; // Generate file name using current time.
                if (fileExists(new_name)) {
                    /**
                     * It should not write text to an existed file. 
                     * Keep trying until find a nonexist file.
                     */
                    int count=0;
                    string tmp;
                    do {
                        tmp = format("{}_{}", new_name, ++count);
                    } while (fileExists(tmp));
                    new_name = static_cast<string>(tmp);
                }

                file.close();
                file.open(new_name, ios::app);
                if (file.is_open()) {
                    target_filename = static_cast<string>(new_name);
                } else {
                    cerr << "File open fail: " << new_name << endl;
                    return "";
                }
                return new_name;
            }
            return "";
        }
        bool contains_any(string& msg) {
            for (const auto& s : filter_keywords) {
                if (msg.find(s) != string::npos)
                    return true;
            }
            return false;
        }
        
        /* Log colors */
        #define ANSI_DEFAULT      "\033[0m"
        #define ANSI_RED          "\033[31m"
        #define ANSI_YELLOW       "\033[33m"
        #define ANSI_PURPLE       "\033[35m"
        #define ANSI_BOLD_RED     "\033[1;31m"
        #define ANSI_BRIGHT_WHITE "\033[1;37m"

    public:
        enum class LogType {
            _VERBOSE_=0, _DEBUG_=1, _INFO_=2, _WARNING_=3, _ERROR_=4, _FATAL_=5
        };
        /* Constructor. */
        Logger(string&& filename) {
            /* Open the file and start up the log writer. */
            target_filename = static_cast<string>(filename);
            file.open(filename, ios::app);
            if (!file.is_open()) {
                cerr << "File open failed!" << endl;
                exit(0);
            }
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
        inline static bool output_to_console = false;
        /*
         * If the size (Megabytes) of the current file is greater than this contant,
         * then switch to another file.
         * The larger the file, the slower it opens.
         */ 
        inline static size_t max_file_size_mb = 20; 
        inline static vector<string> filter_keywords{}; // Filter the logs by keywords.

        /* !!The main log function logic. */
        template<class... Args>
        void info(const char* file, int line, string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_INFO_) return;
            
            string time = getCurrentTime();
            string content = format(runtime(msg), std::forward<Args>(args)...);
            string log = format(
                "[{}] [info] [{}:{}, tid: {}] : {}", 
                time, file, line, this_thread::get_id(), 
                content
            ); 
            if (contains_any(log)) return; // Filter log by keywords.
            
            q.push(log); // Enqueue
            generate_new_filename();
        }

        template<class... Args>
        void verbose(const char* file, int line, string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_VERBOSE_) return;

            string time = getCurrentTime();
            string log;
            string content = format(runtime(msg), std::forward<Args>(args)...);
            if (output_to_console) {
                log = format(
                    "[{}] {}[verbose]{} [{}:{}, tid: {}] : {}", 
                    time, ANSI_PURPLE, ANSI_DEFAULT, 
                    file, line, this_thread::get_id(), 
                    content
                ); 
            } else {
                log = format(
                    "[{}] [verbose] [{}:{}, tid: {}] : {}", 
                    time, file, line, this_thread::get_id(), 
                    content
                );
            }
            if (contains_any(log)) return;
            
            q.push(log); // Enqueue
            generate_new_filename();
        }

        template<class... Args>
        void debug(const char* file, int line, string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_DEBUG_) return;

            string time = getCurrentTime();
            string log;
            string content = format(runtime(msg), std::forward<Args>(args)...);
            if (output_to_console) {
                log = format(
                    "[{}] {}[debug]{} [{}:{}, tid: {}] : {}", 
                    time, ANSI_BRIGHT_WHITE, ANSI_DEFAULT, 
                    file, line, this_thread::get_id(), 
                    content
                ); 
            } else {
                log = format(
                    "[{}] [debug] [{}:{}, tid: {}] : {}", 
                    time, file, line, this_thread::get_id(), 
                    content
                );
            }
            if (contains_any(log)) return;
            
            q.push(log); // Enqueue
            generate_new_filename();
        }

        template<class... Args>
        void warning(const char* file, int line, string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_WARNING_) return;

            string time = getCurrentTime();
            string log;
            string content = format(runtime(msg), std::forward<Args>(args)...);
            if (output_to_console) {
                log = format(
                    "[{}] {}[warning]{} [{}:{}, tid: {}] : {}", 
                    time, ANSI_YELLOW, ANSI_DEFAULT, 
                    file, line, this_thread::get_id(), 
                    content
                ); 
            } else {
                log = format(
                    "[{}] [warning] [{}:{}, tid: {}] : {}", 
                    time, file, line, this_thread::get_id(), 
                    content
                );
            }
            if (contains_any(log)) return;

            q.push(log); // Enqueue
            generate_new_filename();
        }

        template<class... Args>
        void error(const char* file, int line, string&& msg, Args&&... args) {
            if (minimum_log_type > LogType::_ERROR_) return;

            string time = getCurrentTime();
            string log;
            string content = format(runtime(msg), std::forward<Args>(args)...);
            if (output_to_console) {
                log = format(
                    "[{}] {}[error]{} [{}:{}, tid: {}] : {}", 
                    time, ANSI_RED, ANSI_DEFAULT, 
                    file, line, this_thread::get_id(), 
                    content
                ); 
            } else {
                log = format(
                    "[{}] [error] [{}:{}, tid: {}] : {}", 
                    time, file, line, this_thread::get_id(), 
                    content
                );
            }
            if (contains_any(log)) return;
            
            q.push(log); // Enqueue
            generate_new_filename();
        }

        template<class... Args>
        void fatal(const char* file, int line, string&& msg, Args&&... args) {
            string time = getCurrentTime();

            string log;
            string content = format(runtime(msg), std::forward<Args>(args)...);
            if (output_to_console) {
                log = format(
                    "[{}] {}[fatal error]{} [{}:{}, tid: {}] : {}", 
                    time, ANSI_BOLD_RED, ANSI_DEFAULT, 
                    file, line, this_thread::get_id(), 
                    content
                ); 
            } else {
                log = format(
                    "[{}] [fatal error] [{}:{}, tid: {}] : {}", 
                    time, file, line, this_thread::get_id(), 
                    content
                );
            }
            if (contains_any(log)) return; // I think it need not to filter...

            q.push(log); // Enqueue
            generate_new_filename();
        }

        
    }; // class Logger

} // namespace FishLogger

#define LOG_INFO(...)     FishLogger::g_logger->info(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_VERBOSE(...)  FishLogger::g_logger->verbose(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_DEBUG(...)    FishLogger::g_logger->debug(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_WARNING(...)  FishLogger::g_logger->warning(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(...)    FishLogger::g_logger->error(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_FATAL(...)    FishLogger::g_logger->fatal(__FILE__, __LINE__, __VA_ARGS__)

namespace FishLogger {
    inline unique_ptr<Logger> g_logger = nullptr;
}