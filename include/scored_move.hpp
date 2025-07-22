#pragma once

#include "move.hpp"

struct ScoredMove{
    double eval;
    Move move;
    ScoredMove(double eval, Move move) : eval(eval), move(move) {}
    ScoredMove() {}
    bool operator<(const ScoredMove& other) const { return eval > other.eval; }
};