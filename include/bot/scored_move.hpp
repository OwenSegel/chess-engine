#pragma once

#include "move_gen/move.hpp"

struct ScoredMove{
    int eval;
    Move move;
    ScoredMove(int eval, Move move) : eval(eval), move(move) {}
    ScoredMove() {}
    bool operator<(const ScoredMove& other) const { return eval > other.eval; }
    bool operator>(const ScoredMove& other) const { return eval < other.eval; }
};