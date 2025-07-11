#include "board.hpp"
#include "move.hpp"
#include "magic_bitboards.hpp"
#include "move_generation.hpp"
#include "precomputed_moves.hpp"
#include <vector>
#include <cstdint>
#include <iostream>


// Squares that must be empty for castling (white)
static constexpr uint64_t whiteShortCastleEmptyMask = (1ULL << 5) | (1ULL << 6);   // f1, g1
static constexpr uint64_t whiteLongCastleEmptyMask = (1ULL << 1) | (1ULL << 2) | (1ULL << 3); // b1, c1, d1
static constexpr int kingOffset = 56;
static constexpr uint64_t firstRankMask = 0b11111111ULL;
static constexpr uint64_t lastRankMask = firstRankMask << kingOffset;

static void generateBitboardMoves(int from, uint64_t squaresTo, std::vector<Move>& moves)
{
    for (int i = 0; i < 64; i++) if (squaresTo & (1ULL << i)) moves.emplace_back(from, i);
}

static void generatePromotionMoves(int from, uint64_t squaresTo, std::vector<Move>& moves)
{
    for (int i = 0; i < 8; i++) if (squaresTo & (1ULL << i)) for (int promoPiece = 0; i < 5; i++) moves.emplace_back(from, i, promoPiece);
    for (int i = 56; i < 64; i++) if (squaresTo & (1ULL << i)) for (int promoPiece = 0; i < 5; i++) moves.emplace_back(from, i, promoPiece);
}

static void castlingMoves(uint64_t allPieces, bool turn, bool canCastleShort, bool canCastleLong, std::vector<Move>& moves)
{
    int offset = turn ? 0 : kingOffset;
    if (canCastleShort && ((~allPieces >> offset) & whiteShortCastleEmptyMask) == whiteShortCastleEmptyMask)
        moves.emplace_back(Move::ShortCastle());
    if (canCastleLong && ((~allPieces >> offset) & whiteLongCastleEmptyMask) == whiteLongCastleEmptyMask)
        moves.emplace_back(Move::LongCastle());
}

std::vector<Move> generateMoves(const Board& board, bool turn)
{

    std::array<uint64_t, 12> bitboards = board.getBitboards();
    uint64_t oppPieces = board.oppPieces();
    uint64_t ownPieces = board.ownPieces();
    uint64_t allPieces = ownPieces | oppPieces;
    int epSquare = board.enPassantSquare();
    bool canCastleLong = turn ? board.canCastleLongWhite() : board.canCastleLongBlack();
    bool canCastleShort = turn ? board.canCastleShortWhite() : board.canCastleShortBlack();
    int add = turn ? 0 : 6;
    std::vector<Move> allMoves;

    for (int i = 0; i < 64; i++){

        // pawns
        if (bitboards[add] & (1ULL << i)){
            uint64_t movesMask = diagPawnMoves(turn, i);
            // right now only taking moves have been generated
            if (epSquare != -1 && movesMask & (1ULL << epSquare)) allMoves.emplace_back(i, epSquare, true);
            movesMask &= oppPieces;
            movesMask |= pushPawnMoves(turn, i, allPieces) & ~allPieces;
            uint64_t promoMoves = movesMask & (firstRankMask | lastRankMask);
            generatePromotionMoves(i, promoMoves, allMoves);
            // remove promo moves from all moves
            movesMask &= ~promoMoves;
            generateBitboardMoves(i, movesMask, allMoves);
        }

        // knights
        else if (bitboards[add+1] & (1ULL << i))
            generateBitboardMoves(i, knightMoves(i) & ~ownPieces, allMoves);

        // king
        else if (bitboards[add+5] & (1ULL << i)){
            generateBitboardMoves(i, kingMoves(i) & ~ownPieces, allMoves);
            castlingMoves(allPieces, turn, canCastleShort, canCastleLong, allMoves);
        }

        // MAGIC BITBOARDS
        // Bishops
        else if (bitboards[add+2] & (1ULL << i))
            generateBitboardMoves(i, bishopMoves(i, allPieces, ownPieces), allMoves);

        // Rooks
        else if (bitboards[add+3] & (1ULL << i))
            generateBitboardMoves(i, rookMoves(i, allPieces, ownPieces), allMoves);

        // Queen
        else if (bitboards[add+4] & (1ULL << i)){
            uint64_t moves = bishopMoves(i, allPieces, ownPieces) | rookMoves(i, allPieces, ownPieces);
            generateBitboardMoves(i, moves, allMoves);
        }

    }

    return allMoves;

}

uint64_t generateAttackingMask(const Board& board, bool turn)
{
    std::array<uint64_t, 12> bitboards = board.getBitboards();
    uint64_t oppPieces = board.oppPieces();
    uint64_t ownPieces = board.ownPieces();
    uint64_t allPieces = ownPieces | oppPieces;
    int add = turn ? 0 : 6;

    uint64_t moves = 0ULL;

    for (int i = 0; i < 64; i++){

        // pawns
        if (bitboards[add] & (1ULL << i)) moves |= diagPawnMoves(turn, i);
        // knights
        else if (bitboards[add+1] & (1ULL << i)) moves |= knightMoves(i) & ~ownPieces;

        // no need for king moves. king cannot be attacking other king which is the purpose of this function

        // Bishops
        else if (bitboards[add+2] & (1ULL << i)) moves |= bishopMoves(i, allPieces, ownPieces);
        // Rooks
        else if (bitboards[add+3] & (1ULL << i)) moves |= rookMoves(i, allPieces, ownPieces);
        // Queen
        else if (bitboards[add+4] & (1ULL << i)) moves |= bishopMoves(i, allPieces, ownPieces) | rookMoves(i, allPieces, ownPieces);
    }

    return moves;
}