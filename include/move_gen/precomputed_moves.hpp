#pragma once

#include "move_gen/magic_bitboards.hpp"
#include <array>
#include <cstdint>
#include <algorithm>

static const std::array<uint64_t, 64> generateDiagonalPawnMoves(bool isWhite);
static uint64_t generateDiagonalPawnMovesAtSquare(bool isWhite, int sq);
static const std::array<uint64_t, 64> generateKnightMoves();
static uint64_t generateKnightMovesAtSquare(int sq);
static const std::array<uint64_t, 64> generateKingMoves();
static uint64_t generateKingMovesAtSquare(int sq);
uint64_t diagPawnMoves(bool whiteTurn, int sq);
uint64_t pushPawnMoves(bool whiteTurn, int sq, uint64_t allPieces);
uint64_t knightMoves(int sq);
uint64_t kingMoves(int sq);