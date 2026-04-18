/* The example usage of FishLogger header. */

#include "fishlogger.hpp"
#include <iostream>

using namespace std;
using namespace FishLogger;

int main(int argc, char* argv[]) {
    Logger log("test.log");
    log.info("info test");
    log.debug("debug test");
    log.verbose("verbose test");
    log.warning("warning test");
    log.error("error test");
    log.fatal("fatal test");
    
    return 0;
}