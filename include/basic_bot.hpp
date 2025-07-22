#pragma once

#include "board.hpp"
#include "move.hpp"
#include "scored_move.hpp"
#include <vector>
#include <limits>
#include <algorithm>
#include <iostream>
#include <string>

static constexpr int MAX_EVAL = INT_MAX;
static constexpr int MIN_EVAL = INT_MIN;
static constexpr int MATE_SCORE = 100000;

ScoredMove basicBotBestMove(Board& board, int maxDepth);
// std::pair<Move, int> basicBotBestMove(Board& board, int depth);
double benchmark(std::string fen, int depth);
void setStopSearch(bool b);