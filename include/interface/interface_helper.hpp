#pragma once

#include "board/board.hpp"
#include "move_gen/move.hpp"
#include <iostream>
#include <array>
#include <cstdint>
#include <vector>

void printBoard(const std::array<uint64_t, 12>& bitboards);
void printBitboard(uint64_t bitboard);
void printMove(const Move& move, bool isCapture);
void printMoveList(const std::vector<Move>& moves, Board& board);
void printUpdate(const Move& move, const Board& board);