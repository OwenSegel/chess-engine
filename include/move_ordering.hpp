#pragma once

#include "move.hpp"
#include "board.hpp"
#include <vector>
#include <array>

void orderMoves(std::vector<Move>& moves, Board& board);
void addKillerMove(const Move& move, int ply);