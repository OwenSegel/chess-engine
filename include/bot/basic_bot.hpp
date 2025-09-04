#pragma once

#include "bot/transposition_table.hpp"
#include "bot/move_ordering.hpp"
#include "bot/scored_move.hpp"
#include "bot/opening_book.hpp"
#include "board/board.hpp"
#include "move_gen/move.hpp"
#include "interface/uci.hpp"
#include <vector>
#include <limits>
#include <algorithm>
#include <string>
#include <array>
#include <iostream>

static constexpr int MAX_EVAL = INT_MAX;
static constexpr int MIN_EVAL = INT_MIN;
static constexpr int MATE_SCORE = 100000;
static constexpr int MAX_DEPTH = 250;

int evaluate(Board& board);
ScoredMove iterativeDeepening(Board& board, int maxDepth);
std::string basicBotBestMove(Board& board, int maxDepth);

void loadNNUE(const std::string filename);
int staticEvalNNUE(Board& b);
void clearTT();
void setStopSearch(bool b);
void setDebug(bool b);