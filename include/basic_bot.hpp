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
static constexpr int MAX_DEPTH = 250;

int evaluate(const Board& board);
std::string basicBotBestMove(Board& board, int maxDepth);
void setStopSearch(bool b);
void setDebug(bool b);