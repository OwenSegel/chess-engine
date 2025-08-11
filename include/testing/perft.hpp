#pragma once

#include "board/board.hpp"
#include "board/undo.hpp"
#include "move_gen/move.hpp"
#include "interface/interface_helper.hpp"
#include "move_gen/precomputed_moves.hpp"
#include <vector>
#include <chrono>
#include <string>

// captures - 0
// ep - 1
// castles - 2
// promos - 3
static std::array<uint64_t, 4> moveTypes;
static uint64_t totalNodes = 0;

uint64_t perftCount(Board& board, int depth);
double benchmarkPerft(const std::string& fen, int depth);
bool perftCheck(const std::string& fen, int depth, int expectedNodes, int captures, int eps, int castles, int promos);