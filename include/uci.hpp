#pragma once

#include "board.hpp"
#include "basic_bot.hpp"
#include "move.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

Move parseMove(const std::string& uci, const Board& board);
std::string moveToUCI(const Move& move);
void uciLoop();