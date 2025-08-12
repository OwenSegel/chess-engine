#pragma once

#include "board/board.hpp"
#include "board/undo.hpp"
#include "move_gen/move.hpp"
#include "interface/interface_helper.hpp"
#include "move_gen/precomputed_moves.hpp"
#include <vector>
#include <chrono>
#include <string>

static uint64_t totalNodes = 0;
static std::array<int, 6> counts;

uint64_t perftCount(Board& board, int depth);
double perftNPS(Board b, int depth);
std::array<int, 6> perftTest(Board b, int depth);