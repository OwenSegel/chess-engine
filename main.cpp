#include "precomputed_moves.hpp"
#include "uci.hpp"
#include "basic_bot.hpp"
#include "board.hpp"
#include "transposition_table.hpp"
#include "opening_book.hpp"
#include <thread>

// undo vs copy benchmark

int main()
{
    precomputeMoves();
    generateZobristNumbers();
    initBook();

    uciLoop();
    return 0;
}