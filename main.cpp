#include "interface/uci.hpp"
#include <thread>

// undo vs copy benchmark

int main()
{

    // precomputeMoves();
    // generateZobristNumbers();
    initBook();

    uciLoop();
    return 0;
}