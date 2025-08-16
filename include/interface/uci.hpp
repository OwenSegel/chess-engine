#pragma once

#include "board/board.hpp"
#include "move_gen/move.hpp"
#include "bot/basic_bot.hpp"
#include "bot/scored_move.hpp"
#include "bot/transposition_table.hpp"
#include "testing/perft.hpp"
#include "testing/tests.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <thread>
#include <unistd.h>
#include <sys/resource.h>

Move parseMove(const std::string& uci, const Board& board);
std::string moveToUCI(const Move& move);
void uciLoop();