#pragma once

#include "board.hpp"
#include "move.hpp"
#include "magic_bitboards.hpp"
#include "precomputed_moves.hpp"
#include <vector>
#include <cstdint>

#define FOR_EACH_BIT(bitboard, square) \
    for (uint64_t _bb = (bitboard); _bb != 0; _bb &= _bb - 1) \
        for (int square = __builtin_ctzll(_bb), _once = 1; _once; _once = 0)

class Board;  // forward declaration

bool isSquareAttacked(const Board& board, bool turn, int square);
void generateCaptures(const Board& board, bool turn, std::vector<Move>& allMoves);
void generateMoves(const Board& board, bool turn, std::vector<Move>& allMoves);