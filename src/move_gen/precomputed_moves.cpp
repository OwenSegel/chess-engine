#include "move_gen/precomputed_moves.hpp"
#include "move_gen/magic_bitboards.hpp"
#include <array>
#include <cstdint>
#include <algorithm>

static constexpr std::array<int, 8> knightMoveOffsets = { -17, -15, -10, -6, 6, 10, 15, 17 };
static constexpr std::array<int, 8> kingMoveOffsets = { -9, -8, -7, -1, 1, 7, 8, 9 };

const std::array<uint64_t, 64> generateDiagonalPawnMoves(bool isWhite)
{
    std::array<uint64_t, 64> moves{};
    // pawns cannot be on first or last rank
    for (int sq = 0; sq < 8; sq++) moves[sq] = 0ULL;
    for (int sq = 8; sq < 56; sq++) moves[sq] = generateDiagonalPawnMovesAtSquare(isWhite, sq);
    for (int sq = 56; sq < 64; sq++) moves[sq] = 0ULL;
    return moves;
}

uint64_t generateDiagonalPawnMovesAtSquare(bool isWhite, int sq)
{
    uint64_t moves = 0ULL;
    int dir = isWhite ? 8 : -8;
    // cannot take to the right if on rightmost file and same for left
    if (sq%8 != 7) moves |= 1ULL << (sq+dir+1);
    if (sq%8 != 0) moves |= 1ULL << (sq+dir-1);
    return moves;
}

const std::array<uint64_t, 64> generateKnightMoves()
{
    std::array<uint64_t, 64> moves{};
    for (int sq = 0; sq < 64; sq++) moves[sq] = generateKnightMovesAtSquare(sq);
    return moves;
}

uint64_t generateKnightMovesAtSquare(int sq)
{
    uint64_t moves = 0ULL;
    int rankFrom = sq/8;
    int fileFrom = sq%8;

    for (int offset : knightMoveOffsets){

        int to = sq + offset;
        if (to < 0 || to >= 64) continue;

        int rankDiff = std::abs(rankFrom-to/8);
        int fileDiff = std::abs(fileFrom-to%8);
        if ((rankDiff == 2 && fileDiff == 1) || (rankDiff == 1 && fileDiff == 2)) moves |= 1ULL << to;
    }

    return moves;
}

const std::array<uint64_t, 64> generateKingMoves()
{
    std::array<uint64_t, 64> moves{};
    for (int sq = 0; sq < 64; sq++) moves[sq] = generateKingMovesAtSquare(sq);
    return moves;
}

uint64_t generateKingMovesAtSquare(int sq)
{
    uint64_t moves = 0ULL;
    int rankFrom = sq / 8;
    int fileFrom = sq % 8;

    for (int offset : kingMoveOffsets){

        int to = sq + offset;
        if (to < 0 || to >= 64) continue;

        int rankTo = to / 8;
        int fileTo = to % 8;

        int rankDiff = abs(rankTo - rankFrom);
        int fileDiff = abs(fileTo - fileFrom);

        if (rankDiff <= 1 && fileDiff <= 1){
            moves |= 1ULL << to;
        }

    }

    return moves;
}

static const std::array<uint64_t, 64> whitePushPawnMoveTable = generateDiagonalPawnMoves(true);
static const std::array<uint64_t, 64> blackPushPawnMoveTable = generateDiagonalPawnMoves(true);
static const std::array<uint64_t, 64> whiteDiagonalPawnMoveTable = generateDiagonalPawnMoves(true);
static const std::array<uint64_t, 64> blackDiagonalPawnMoveTable = generateDiagonalPawnMoves(false);
static const std::array<uint64_t, 64> knightMoveTable = generateKnightMoves();
static const std::array<uint64_t, 64> kingMoveTable = generateKingMoves();

// uint64_t pushPawnMoves(bool whiteTurn, int sq, uint64_t allPieces)
// {
//     uint64_t moves = 0ULL;
//     int offset = whiteTurn ? 8 : -8;
//     int rank = sq >> 3;
//     int startingRank = whiteTurn ? 1: 6;

//     if (~allPieces & (1ULL << (sq + offset))){
//         moves |= 1ULL << (sq+offset);
//         if (rank == startingRank && (~allPieces & (1ULL << (sq+2*offset)))) moves |= 1ULL << (sq+2*offset);
//     }
//     return moves;
// }
// change in future
uint64_t pushPawnMoves(bool whiteTurn, int sq, uint64_t allPieces)
{
    uint64_t moves = 0ULL;
    int offset = whiteTurn ? 8 : -8;
    int rank = sq >> 3;
    int startingRank = whiteTurn ? 1: 6;

    if (~allPieces & (1ULL << (sq + offset))){
        moves |= 1ULL << (sq+offset);
        if (rank == startingRank && (~allPieces & (1ULL << (sq+2*offset)))) moves |= 1ULL << (sq+2*offset);
    }
    return moves;
}

uint64_t diagPawnMoves(bool whiteTurn, int sq) { return whiteTurn ? whiteDiagonalPawnMoveTable[sq] : blackDiagonalPawnMoveTable[sq]; }
uint64_t knightMoves(int sq) { return knightMoveTable[sq]; }
uint64_t kingMoves(int sq) { return kingMoveTable[sq]; }