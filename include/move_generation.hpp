#pragma once

#include "move.hpp"
#include "magic_bitboards.hpp"
#include <vector>
#include <cstdint>

class Board;  // forward declaration

uint64_t generateAttackingMask(const Board& board, bool turn);
std::vector<Move> generateMoves(const Board& board, bool turn);