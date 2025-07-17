#include "magic_bitboards.hpp"
#include <array>
#include <cstdint>
#include <algorithm>

static std::array<uint64_t, 64> generateDiagonalPawnMoves(bool isWhite);
static uint64_t generateDiagonalPawnMovesAtSquare(bool isWhite, int sq);
static std::array<uint64_t, 64> generateKnightMoves();
static uint64_t generateKnightMovesAtSquare(int sq);
static std::array<uint64_t, 64> generateKingMoves();
static uint64_t generateKingMovesAtSquare(int sq);
void precomputeMoves();
uint64_t diagPawnMoves(bool whiteTurn, int sq);
uint64_t pushPawnMoves(bool whiteTurn, int sq, uint64_t allPieces);
uint64_t knightMoves(int sq);
uint64_t kingMoves(int sq);