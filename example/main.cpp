/* The example usage of FishLogger header. */
// Happy Coding! 😜

#include "fishlogger.hpp"
#include <iostream>
#include <string>
#include <filesystem>

using namespace std;
using namespace FishLogger;

static string get_current_dir() {
    try {
        return filesystem::canonical("/proc/self/exe").parent_path().string();
    } catch (...) {
        return filesystem::current_path().string();
    }
}

int main(int argc, char* argv[]) {
    // Create logger object.
    g_logger = make_unique<Logger>(get_current_dir() + "a.log");
    // Option: output log to the console.
    Logger::output_to_console = true;
    // Option: Filter logs below verbose.
    Logger::minimum_log_type = Logger::LogType::_VERBOSE_;
    // Option: The maximum size of the file. 
    // If the threshold is exceeded, create a new file.
    Logger::max_file_size_mb = 10; // 10 mb
    // Option: Log keyword filtering switch.
    // If the log content contains keywords, it will be ignored.
    Logger::filter_keywords = {"apple", "banana", "orange"};

    // tests
    LOG_INFO("info test");
    LOG_VERBOSE("verbose test");
    LOG_ERROR("error test");
    LOG_WARNING("warning test");
    LOG_DEBUG("debug test");
    LOG_FATAL("fatal test");
    // also support format syntax
    LOG_INFO("hello, {}", "world!");
    LOG_VERBOSE("February has {} days", 28);
    LOG_ERROR("{} is wonderful!", "FishLogger");
    
    return 0;
}