#pragma once

#include "move.hpp"
#include "board.hpp"
#include <vector>
#include <array>

int scoreMove(const Move& move, Board& board);
__attribute__((noinline)) void orderMoves(std::vector<Move>& moves, Board& board);
void addKillerMove(const Move& move, int ply);
void initKillers();