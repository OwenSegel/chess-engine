#pragma once

#include "board.hpp"
#include "move.hpp"
#include <vector>
#include <limits>
#include <algorithm>
#include <random>
#include <iostream>

static constexpr int MAX_EVAL = INT_MAX;
static constexpr int MIN_EVAL = INT_MIN;
static constexpr int MATE_EVAL = 100000;

std::pair<Move, int> basicBotbestMove(Board& board, int depth);