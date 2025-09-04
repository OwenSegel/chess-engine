#pragma once

#include <cstdint>
#include <algorithm>

static constexpr int pv = 100;
static constexpr int kv = 300;
static constexpr int bv = 320;
static constexpr int rv = 500;
static constexpr int qv = 900;

struct MaterialInfo
{

    int materialScore;
    int numPawns;
    int numMajors;
    int numMinors;
    int numBishops;
    int numQueens;
    int numRooks;

    uint64_t pawns;
    uint64_t enemyPawns;

    float endgameT;

    MaterialInfo(int numPawns, int numKnights, int numBishops, int numQueens, int numRooks, uint64_t myPawns, uint64_t enemyPawns)
    {
        this->numPawns = numPawns;
        this->numBishops = numBishops;
        this->numQueens = numQueens;
        this->numRooks = numRooks;
        this->pawns = myPawns;
        this->enemyPawns = enemyPawns;

        numMajors = numRooks + numQueens;
        numMinors = numBishops + numKnights;

        materialScore = 0;
        materialScore += numPawns * pv;
        materialScore += numKnights * kv;
        materialScore += numBishops * bv;
        materialScore += numRooks * rv;
        materialScore += numQueens * qv;

        // Endgame Transition (0->1)
        const int queenEndgameWeight = 45;
        const int rookEndgameWeight = 20;
        const int bishopEndgameWeight = 10;
        const int knightEndgameWeight = 10;

        const int endgameStartWeight = 2 * rookEndgameWeight + 2 * bishopEndgameWeight + 2 * knightEndgameWeight + queenEndgameWeight;
        int endgameWeightSum = numQueens * queenEndgameWeight + numRooks * rookEndgameWeight + numBishops * bishopEndgameWeight + numKnights * knightEndgameWeight;
        endgameT = 1 - std::min(1, endgameWeightSum / endgameStartWeight);
    }
};

struct EvaluationData
{
    int materialScore;
    int mopUpScore;
    int pieceSquareScore;
    int pawnScore;
    int pawnShieldScore;


    int Sum()
    {
        return materialScore + mopUpScore + pieceSquareScore + pawnScore + pawnShieldScore;
    }
};