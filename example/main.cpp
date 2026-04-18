/* The example usage of FishLogger header. */

#include "fishlogger.hpp"
#include <iostream>

using namespace std;
using namespace FishLogger;

int main(int argc, char* argv[]) {
    LOG_INFO("info test");
    LOG_ERROR("error test");
    LOG_WARNING("warning test");
    LOG_VERBOSE("verbose test");
    LOG_DEBUG("debug test");
    LOG_FATAL("fatal test");
    
    return 0;
}