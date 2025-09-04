#include "bot/evaluation.hpp"
#include "board/board.hpp"
#include "board/board.hpp"
#include "bot/material_info.hpp"
#include "bot/material_info.hpp"
#include "bot/piece_tables.hpp"
#include <array>
#include <algorithm>
#include <array>

static constexpr int PawnValue = 100;
static constexpr int KnightValue = 300;
static constexpr int BishopValue = 320;
static constexpr int RookValue = 500;
static constexpr int QueenValue = 900;

static constexpr uint64_t fileAMask = 0x0101010101010101ULL;

static constexpr std::array<int, 7> passedPawnBonuses = { 0, 120, 80, 50, 30, 15, 15 };
static constexpr std::array<int, 9> isolatedPawnPenaltyByCount = { 0, -10, -25, -50, -75, -75, -75, -75, -75 };
static constexpr std::array<int, 6> kingPawnShieldScores = { 4, 7, 4, 3, 6, 3 };

const float endgameMaterialStart = RookValue * 2 + BishopValue + KnightValue;

static EvaluationData whiteEval;
static EvaluationData blackEval;
static Board* board;

MaterialInfo getMaterialInfo(bool turn)
{
    auto& bitboards = board->getBitboards();
    int add = turn ? 0 : 6;
    int numPawns = __builtin_popcountll(bitboards[add]);
    int numKnights = __builtin_popcountll(bitboards[add+1]);
    int numBishops = __builtin_popcountll(bitboards[add+2]);
    int numRooks = __builtin_popcountll(bitboards[add+3]);
    int numQueens = __builtin_popcountll(bitboards[add+4]);
    uint64_t myPawns = bitboards[add];
    uint64_t enemyPawns = bitboards[add^6];

    return MaterialInfo(numPawns, numKnights, numBishops, numQueens, numRooks, myPawns, enemyPawns);
}

// Performs static evaluation of the current position.
// The position is assumed to be 'quiet', i.e no captures are available that could drastically affect the evaluation.
// The score that's returned is given from the perspective of whoever's turn it is to move.
// So a positive score means the player who's turn it is to move has an advantage, while a negative score indicates a disadvantage.
int newEvaluate(Board& b)
{

    board = &b;

    MaterialInfo whiteMaterial = getMaterialInfo(true);
    MaterialInfo blackMaterial = getMaterialInfo(false);

    // Score based on number (and type) of pieces on board
    whiteEval.materialScore = whiteMaterial.materialScore;
    blackEval.materialScore = blackMaterial.materialScore;
    // Score based on positions of pieces
    whiteEval.pieceSquareScore = evaluatePieceSquareTables(true, blackMaterial.endgameT);
    blackEval.pieceSquareScore = evaluatePieceSquareTables(false, whiteMaterial.endgameT);
    // Encourage using own king to push enemy king to edge of board in winning endgame
    whiteEval.mopUpScore = mopUpEval(true, whiteMaterial, blackMaterial);
    blackEval.mopUpScore = mopUpEval(false, blackMaterial, whiteMaterial);


    whiteEval.pawnScore = evaluatePawns(true);
    blackEval.pawnScore = evaluatePawns(false);

    whiteEval.pawnShieldScore = kingPawnShield(true, blackMaterial, blackEval.pieceSquareScore);
    blackEval.pawnShieldScore = kingPawnShield(false, whiteMaterial, whiteEval.pieceSquareScore);

    int perspective = board->turn() ? 1 : -1;
    int eval = whiteEval.Sum() - blackEval.Sum();
    return eval * perspective;

}

int kingPawnShield(bool isWhite, MaterialInfo enemyMaterial, float enemyPieceSquareScore)
{

    if (enemyMaterial.endgameT >= 1) return 0;

    int penalty = 0;
    int add = isWhite ? 0 : 6;

    int kingSquare = board->findKing(isWhite);
    int kingFile = kingSquare & 7;

    //int filePenalty = kingOpeningFilePenalty[kingFile];
    int uncastledKingPenalty = 0;
    auto& bitboards = board->getBitboards();

    if (kingFile <= 2 || kingFile >= 5){

        auto& squares = isWhite ? PawnShieldSquaresWhite[kingSquare] : PawnShieldSquaresBlack[kingSquare];
        int size = isWhite ? whiteSizes[kingSquare] : blackSizes[kingSquare];

        for (int i = 0; i < size / 2; i++){
            int shieldSquareIndex = squares[i];
            if (bitboards[shieldSquareIndex] != add){
                if (size > 3 && bitboards[squares[i + 3]] == add) penalty += kingPawnShieldScores[i + 3];
                else penalty += kingPawnShieldScores[i];
            }
        }
        penalty *= penalty;
    }
    else{
        float enemyDevelopmentScore = clamp((enemyPieceSquareScore + 10) / 130.0f, 0, 1);
        uncastledKingPenalty = (int)(50 * enemyDevelopmentScore);
    }

    int openFileAgainstKingPenalty = 0;

    if (enemyMaterial.numRooks > 1 || (enemyMaterial.numRooks > 0 && enemyMaterial.numQueens > 0))
    {

        int clampedKingFile = clamp(kingFile, 1, 6);
        uint64_t myPawns = enemyMaterial.enemyPawns;
        for (int attackFile = clampedKingFile; attackFile <= clampedKingFile + 1; attackFile++)
        {
            uint64_t fileMask = fileAMask << attackFile;
            bool isKingFile = attackFile == kingFile;
            if ((enemyMaterial.pawns & fileMask) == 0)
            {
                openFileAgainstKingPenalty += isKingFile ? 25 : 15;
                if ((myPawns & fileMask) == 0)
                {
                    openFileAgainstKingPenalty += isKingFile ? 15 : 10;
                }
            }

        }
    }

    float pawnShieldWeight = 1 - enemyMaterial.endgameT;
    if (bitboards[add^6+4] == 0) pawnShieldWeight *= 0.6f;

    return (int)((-penalty - uncastledKingPenalty - openFileAgainstKingPenalty) * pawnShieldWeight);
}

int evaluatePawns(bool isWhite)
{
    int add = isWhite ? 0 : 6;
    auto& bitboards = board->getBitboards();
    uint64_t opponentPawns = bitboards[add^6];
    uint64_t friendlyPawns = bitboards[add];
    auto& masks = isWhite ? WhitePassedPawnMask : BlackPassedPawnMask;
    int bonus = 0;
    int numIsolatedPawns = 0;

    //Debug.Log((isWhite ? "Black" : "White") + " has no pieces: " + opponentHasNoPieces);

    FOR_EACH_BIT(friendlyPawns, square)
    {
        uint64_t passedMask = masks[square];
        // Is passed pawn
        if ((opponentPawns & passedMask) == 0)
        {
            int rank = square >> 3;
            int numSquaresFromPromotion = isWhite ? 7 - rank : rank;
            bonus += passedPawnBonuses[numSquaresFromPromotion];
        }

        // Is isolated pawn
        if ((friendlyPawns & AdjacentFileMasks[square & 7]) == 0) numIsolatedPawns++;
    }

    return bonus + isolatedPawnPenaltyByCount[numIsolatedPawns];
}

float endgamePhaseWeight(int materialCountWithoutPawns)
{
    const float multiplier = 1 / endgameMaterialStart;
    return 1 - std::min(1.0f, materialCountWithoutPawns * multiplier);
}

// As game transitions to endgame, and if up material, then encourage moving king closer to opponent king
int mopUpEval(bool isWhite, MaterialInfo myMaterial, MaterialInfo enemyMaterial)
{
    if (myMaterial.materialScore > enemyMaterial.materialScore + PawnValue * 2 && enemyMaterial.endgameT > 0)
    {
        int mopUpScore = 0;

        int friendlyKingSquare = board->findKing(isWhite);
        int opponentKingSquare = board->findKing(!isWhite);
        // Encourage moving king closer to opponent king
        mopUpScore += (14 - OrthogonalDistance[friendlyKingSquare][opponentKingSquare]) * 4;
        // Encourage pushing opponent king to edge of board
        mopUpScore += CenterManhattanDistance[opponentKingSquare] * 10;
        return (int)(mopUpScore * enemyMaterial.endgameT);
    }
    return 0;
}

int countMaterial(bool isWhite)
{
    int add = isWhite ? 0 : 6;
    int material = 0;
    auto& bitboards = board->getBitboards();
    material += bitboards[add] * PawnValue;
    material += bitboards[add+1] * KnightValue;
    material += bitboards[add+2] * BishopValue;
    material += bitboards[add+3] * RookValue;
    material += bitboards[add+4] * QueenValue;

    return material;
}

// inline int evaluatePieceSquareTable(const std::array<int, 64>& table, uint64_t pieces)
// {
//     int value = 0;
//     FOR_EACH_BIT(pieces, sq) value += table[sq];
//     return value;
// }

// int evaluatePieceSquareTables(bool isWhite, float endgameT)
// {

//     int value = 0;
//     int add = isWhite ? 0 : 6;
//     auto& bitboards = board->getBitboards();

//     value += evaluatePieceSquareTable(isWhite ? Rooks : RooksBlack, bitboards[add+3]);
//     value += evaluatePieceSquareTable(isWhite ? Knights : KnightsBlack, bitboards[add+1]);
//     value += evaluatePieceSquareTable(isWhite ? Bishops : BishopsBlack, bitboards[add+2]);
//     value += evaluatePieceSquareTable(isWhite ? Queens : QueensBlack, bitboards[add+4]);

//     int pawnEarly = evaluatePieceSquareTable(isWhite ? Pawns : PawnsBlack, bitboards[add]);
//     int pawnLate = evaluatePieceSquareTable(isWhite ? PawnsEnd : PawnsEndBlack, bitboards[add^6]);

//     value += (int)(pawnEarly * (1 - endgameT));
//     value += (int)(pawnLate * endgameT);

//     int kingEarlyPhase = isWhite ? KingStart[board->findKing(isWhite)] : KingStartBlack[board->findKing(isWhite)];
//     int kingLatePhase = isWhite ? KingEnd[board->findKing(isWhite)] : KingEndBlack[board->findKing(isWhite)];

//     value += (int)(kingEarlyPhase * (1 - endgameT));
//     value += (int)(kingLatePhase * (endgameT));

//     return value;
// }

inline int evaluatePieceSquareTables(bool isWhite, float endgameT)
{
    const int SCALE = 256;  // fixed-point scaling for weights
    int earlyWeight = int((1.0f - endgameT) * SCALE);
    int lateWeight  = int(endgameT * SCALE);

    int value = 0;
    int add = isWhite ? 0 : 6;
    auto& bitboards = board->getBitboards();

    uint64_t pieces;

    // --- Rooks ---
    pieces = bitboards[add + 3];
    while(pieces) {
        int sq = __builtin_ctzll(pieces);
        value += (isWhite ? Rooks[sq] : RooksBlack[sq]);
        pieces &= pieces - 1;
    }

    // --- Knights ---
    pieces = bitboards[add + 1];
    while(pieces) {
        int sq = __builtin_ctzll(pieces);
        value += (isWhite ? Knights[sq] : KnightsBlack[sq]);
        pieces &= pieces - 1;
    }

    // --- Bishops ---
    pieces = bitboards[add + 2];
    while(pieces) {
        int sq = __builtin_ctzll(pieces);
        value += (isWhite ? Bishops[sq] : BishopsBlack[sq]);
        pieces &= pieces - 1;
    }

    // --- Queens ---
    pieces = bitboards[add + 4];
    while(pieces) {
        int sq = __builtin_ctzll(pieces);
        value += (isWhite ? Queens[sq] : QueensBlack[sq]);
        pieces &= pieces - 1;
    }

    // --- Pawns ---
    int pawnEarly = 0;
    pieces = bitboards[add];
    while(pieces) {
        int sq = __builtin_ctzll(pieces);
        pawnEarly += (isWhite ? Pawns[sq] : PawnsBlack[sq]);
        pieces &= pieces - 1;
    }

    int pawnLate = 0;
    pieces = bitboards[add ^ 6];  // enemy pawns
    while(pieces) {
        int sq = __builtin_ctzll(pieces);
        pawnLate += (isWhite ? PawnsEnd[sq] : PawnsEndBlack[sq]);
        pieces &= pieces - 1;
    }

    value += (pawnEarly * earlyWeight) >> 8;
    value += (pawnLate  * lateWeight)  >> 8;

    // --- King ---
    uint64_t kingBB = bitboards[add + 5];
    int kingSq = __builtin_ctzll(kingBB);

    int kingEarlyPhase = isWhite ? KingStart[kingSq] : KingStartBlack[kingSq];
    int kingLatePhase  = isWhite ? KingEnd[kingSq]   : KingEndBlack[kingSq];

    value += (kingEarlyPhase * earlyWeight) >> 8;
    value += (kingLatePhase  * lateWeight)  >> 8;

    return value;
}

double clamp(float v, float min, float max)
{
    return std::min(max, std::max(min, v));
}