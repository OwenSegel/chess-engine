#include "interface/uci.hpp"
#include "testing/benchmarks.hpp"
#include <thread>

int main()
{
    // https://developer.apple.com/library/archive/documentation/Performance/Conceptual/ManagingMemory/Articles/FindingLeaks.html
    // memory sanitizer
    uciLoop();
    return 0;
}