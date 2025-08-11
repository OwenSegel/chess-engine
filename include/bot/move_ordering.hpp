#pragma once

#include "bot/scored_move.hpp"
#include "bot/transposition_table.hpp"
#include "board/board.hpp"
#include <vector>
#include <array>
#include <algorithm>

void orderMoves(std::vector<Move>& moves, Board& board);
void addKillerMove(const Move& move, int ply);