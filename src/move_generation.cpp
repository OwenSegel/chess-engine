#include "board.hpp"
#include "move.hpp"
#include "magic_bitboards.hpp"
#include "move_generation.hpp"
#include "precomputed_moves.hpp"
#include "interface_helper.hpp"
#include <vector>
#include <cstdint>
#include <iostream>


// Squares that must be empty for castling (white)
static constexpr uint64_t whiteShortCastleEmptyMask = (1ULL << 5) | (1ULL << 6);   // f1, g1
static constexpr uint64_t whiteLongCastleEmptyMask = (1ULL << 1) | (1ULL << 2) | (1ULL << 3); // b1, c1, d1
static constexpr int kingOffset = 56;
static constexpr uint64_t firstRankMask = 0xFFULL;
static constexpr uint64_t lastRankMask = firstRankMask << kingOffset;
static constexpr uint64_t promotionRankMask = firstRankMask | lastRankMask;
static constexpr uint64_t fileAMask = 0x0101010101010101ULL;
static constexpr uint64_t fileHMask = 0x8080808080808080ULL;

static void generateBitboardMoves(int from, int pieceType, uint64_t squaresTo, std::vector<Move>& moves)
{
    FOR_EACH_BIT(squaresTo, to) moves.emplace_back(from, to, pieceType);
}

static void generatePromotionMoves(int from, uint64_t squaresTo, std::vector<Move>& moves)
{
    FOR_EACH_BIT(squaresTo, to){
        moves.emplace_back(from, to, 0, Move::Type::Promotion, 1);
        moves.emplace_back(from, to, 0, Move::Type::Promotion, 2);
        moves.emplace_back(from, to, 0, Move::Type::Promotion, 3);
        moves.emplace_back(from, to, 0, Move::Type::Promotion, 4);
    }
}

static void castlingMoves(uint64_t allPieces, bool turn, bool canCastleShort, bool canCastleLong, std::vector<Move>& moves)
{
    int offset = turn ? 0 : kingOffset;
    if (canCastleShort && (allPieces & (whiteShortCastleEmptyMask << offset)) == 0)
        moves.emplace_back(Move::ShortCastle());
    if (canCastleLong && (allPieces & (whiteLongCastleEmptyMask << offset)) == 0)
        moves.emplace_back(Move::LongCastle());
}

void generateMoves(const Board& board, bool turn, std::vector<Move>& allMoves)
{

    auto& bitboards = board.getBitboards();
    uint64_t oppPieces = board.oppPieces();
    uint64_t ownPieces = board.ownPieces();
    uint64_t allPieces = ownPieces | oppPieces;
    int epSquare = board.enPassantSquare();
    bool canCastleLong = turn ? board.canCastleLongWhite() : board.canCastleLongBlack();
    bool canCastleShort = turn ? board.canCastleShortWhite() : board.canCastleShortBlack();
    int add = turn ? 0 : 6;

    // pawns
    FOR_EACH_BIT(bitboards[add], to){

        uint64_t movesMask = diagPawnMoves(turn, to);

        // can only take opp pieces
        if (epSquare != -1 && movesMask & (1ULL << epSquare)) allMoves.emplace_back(to, epSquare, 0, Move::Type::EnPassant);
        movesMask &= oppPieces;

        movesMask |= pushPawnMoves(turn, to, allPieces) & ~allPieces;

        uint64_t promoMoves = movesMask & promotionRankMask;
        generatePromotionMoves(to, promoMoves, allMoves);

        // remove promo moves from all moves
        movesMask &= ~promoMoves;
        generateBitboardMoves(to, 0, movesMask, allMoves);
    }

    // knights
    FOR_EACH_BIT(bitboards[add+1], to) generateBitboardMoves(to, 1, knightMoves(to) & ~ownPieces, allMoves);

    // bishops
    FOR_EACH_BIT(bitboards[add+2], to) generateBitboardMoves(to, 2, bishopMoves(to, allPieces, ownPieces), allMoves);

    // rooks
    FOR_EACH_BIT(bitboards[add+3], to) generateBitboardMoves(to, 3, rookMoves(to, allPieces, ownPieces), allMoves);

    // queens
    FOR_EACH_BIT(bitboards[add+4], to) generateBitboardMoves(to, 4, bishopMoves(to, allPieces, ownPieces) | rookMoves(to, allPieces, ownPieces), allMoves);

    // only one king per side
    uint64_t king = bitboards[add+5];
    if (king){
        int to = __builtin_ctzll(king);
    
        generateBitboardMoves(to, 5, kingMoves(to) & ~ownPieces, allMoves);
        castlingMoves(allPieces, turn, canCastleShort, canCastleLong, allMoves);
    }

}

bool isSquareAttacked(const Board& board, bool turn, int square)
{

    auto& bitboards = board.getBitboards();
    int add = turn ? 0 : 6;
    uint64_t sq = 1ULL << square;

    
    uint64_t pawnAttackers = turn
        ? ((sq & ~fileAMask) >> 9) | ((sq & ~fileHMask) >> 7)
        : ((sq & ~fileAMask) << 7) | ((sq & ~fileHMask) << 9);
    if (pawnAttackers & bitboards[add]) return true;

    if (knightMoves(square) & bitboards[add+1]) return true;
    if (kingMoves(square) & bitboards[add+5]) return true;

    uint64_t allPieces = board.allPieces();

    if (bishopMoves(square, allPieces) & (bitboards[add+2] | bitboards[add+4])) return true;
    if (rookMoves(square, allPieces)   & (bitboards[add+3] | bitboards[add+4])) return true;

    return false;

}

uint64_t generateAttackingMask(const Board& board, bool turn)
{
    auto& bitboards = board.getBitboards();
    uint64_t oppPieces = board.oppPieces();
    uint64_t ownPieces = board.ownPieces();
    uint64_t allPieces = ownPieces | oppPieces;
    int add = turn ? 0 : 6;

    uint64_t moves = 0ULL;

    // pawns
    FOR_EACH_BIT(bitboards[add], to) moves |= diagPawnMoves(turn, to);
    // knights
    FOR_EACH_BIT(bitboards[add+1], to) moves |= knightMoves(to) & ~ownPieces;
    // Bishops
    FOR_EACH_BIT(bitboards[add+2], to) moves |= bishopMoves(to, allPieces, ownPieces);
    // Rooks
    FOR_EACH_BIT(bitboards[add+3], to) moves |= rookMoves(to, allPieces, ownPieces);
    // Queen
    FOR_EACH_BIT(bitboards[add+4], to) moves |= bishopMoves(to, allPieces, ownPieces) | rookMoves(to, allPieces, ownPieces);
    // king
    FOR_EACH_BIT(bitboards[add+5], to) moves |= kingMoves(to) & ~ownPieces;

    return moves;
}