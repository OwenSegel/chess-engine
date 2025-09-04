#include "move_gen/move_generation.hpp"
#include "move_gen/move.hpp"
#include "move_gen/magic_bitboards.hpp"
#include "move_gen/precomputed_moves.hpp"
#include "board/board.hpp"
#include <vector>
#include <cstdint>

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
        moves.emplace_back(Move::ShortCastle(turn));
    if (canCastleLong && (allPieces & (whiteLongCastleEmptyMask << offset)) == 0)
        moves.emplace_back(Move::LongCastle(turn));
}

void generateMoves(const Board& board, bool turn, std::vector<Move>& allMoves)
{

    auto& bitboards = board.getBitboards();
    uint64_t ownPieces = turn ? board.getWhitePieces() : board.getBlackPieces();
    uint64_t oppPieces = turn ? board.getBlackPieces() : board.getWhitePieces();
    bool canCastleLong = turn ? board.canCastleLongWhite() : board.canCastleLongBlack();
    bool canCastleShort = turn ? board.canCastleShortWhite() : board.canCastleShortBlack();
    uint64_t allPieces = board.allPieces();
    int epSquare = board.enPassantSquare();
    int add = turn ? 0 : 6;

    // pawns
    FOR_EACH_BIT(bitboards[add], from){

        uint64_t movesMask = diagPawnMoves(turn, from);

        // can only take opp pieces
        if (epSquare != -1 && movesMask & (1ULL << epSquare)) allMoves.emplace_back(Move::EnPassant(from, epSquare));
        movesMask &= oppPieces;

        movesMask |= pushPawnMoves(turn, from, allPieces) & ~allPieces;

        uint64_t promoMoves = movesMask & promotionRankMask;
        generatePromotionMoves(from, promoMoves, allMoves);

        // remove promo moves from all moves
        movesMask &= ~promoMoves;
        generateBitboardMoves(from, 0, movesMask, allMoves);
    }

    FOR_EACH_BIT(bitboards[add+1], from) generateBitboardMoves(from, 1, knightMoves(from) & ~ownPieces, allMoves);
    FOR_EACH_BIT(bitboards[add+2], from) generateBitboardMoves(from, 2, bishopMoves(from, allPieces, ownPieces), allMoves);
    FOR_EACH_BIT(bitboards[add+3], from) generateBitboardMoves(from, 3, rookMoves(from, allPieces, ownPieces), allMoves);
    FOR_EACH_BIT(bitboards[add+4], from) generateBitboardMoves(from, 4, bishopMoves(from, allPieces, ownPieces) | rookMoves(from, allPieces, ownPieces), allMoves);

    if (bitboards[add+5]){
        int to = __builtin_ctzll(bitboards[add+5]);
        generateBitboardMoves(to, 5, kingMoves(to) & ~ownPieces, allMoves);
        castlingMoves(allPieces, turn, canCastleShort, canCastleLong, allMoves);
    }

}

void generateCaptures(const Board& board, bool turn, std::vector<Move>& allMoves)
{

    auto& bitboards = board.getBitboards();
    uint64_t ownPieces = turn ? board.getWhitePieces() : board.getBlackPieces();
    uint64_t oppPieces = turn ? board.getBlackPieces() : board.getWhitePieces();
    uint64_t allPieces = ownPieces | oppPieces;
    int epSquare = board.enPassantSquare();
    int add = turn ? 0 : 6;

    FOR_EACH_BIT(bitboards[add], from){

        uint64_t movesMask = diagPawnMoves(turn, from);

        // can only take opp pieces
        if (epSquare != -1 && movesMask & (1ULL << epSquare)) allMoves.emplace_back(Move::EnPassant(from, epSquare));
        movesMask &= oppPieces;

        uint64_t promoMoves = (pushPawnMoves(turn, from, allPieces) | movesMask) & promotionRankMask;
        generatePromotionMoves(from, promoMoves, allMoves);

        // remove promo moves from all moves
        movesMask &= ~promotionRankMask;
        generateBitboardMoves(from, 0, movesMask, allMoves);

    }

    FOR_EACH_BIT(bitboards[add+1], from) generateBitboardMoves(from, 1, knightMoves(from) & oppPieces, allMoves);
    FOR_EACH_BIT(bitboards[add+2], from) generateBitboardMoves(from, 2, bishopMoves(from, allPieces, ownPieces) & oppPieces, allMoves);
    FOR_EACH_BIT(bitboards[add+3], from) generateBitboardMoves(from, 3, rookMoves(from, allPieces, ownPieces) & oppPieces, allMoves);
    FOR_EACH_BIT(bitboards[add+4], from)
        generateBitboardMoves(from, 4, (bishopMoves(from, allPieces, ownPieces) | rookMoves(from, allPieces, ownPieces)) & oppPieces, allMoves);

    if (bitboards[add+5]){
        int sq = __builtin_ctzll(bitboards[add+5]);
        generateBitboardMoves(sq, 5, kingMoves(sq) & oppPieces, allMoves);
    }

}

bool isSquareAttacked(const Board& board, bool turn, int square)
{

    // std::vector<Move> moves;
    // moves.reserve(218);
    // generateMoves(board, board.turn(), moves);
    // for (const Move& m : moves) if (m.to() == square) return true;
    auto& bitboards = board.getBitboards();
    int add = turn ? 0 : 6;
    uint64_t sq = 1ULL << square;

    if (knightMoves(square) & bitboards[add+1]) return true;

    uint64_t allPieces = board.allPieces();

    if (bishopMoves(square, allPieces) & (bitboards[add+2] | bitboards[add+4])) return true;
    if (rookMoves(square, allPieces)   & (bitboards[add+3] | bitboards[add+4])) return true;

    uint64_t pawnAttackers = turn
        ? ((sq & ~fileAMask) >> 9) | ((sq & ~fileHMask) >> 7)
        : ((sq & ~fileAMask) << 7) | ((sq & ~fileHMask) << 9);
    if (pawnAttackers & bitboards[add]) return true;
    if (kingMoves(square) & bitboards[add+5]) return true;

    return false;

}