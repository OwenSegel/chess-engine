#pragma once

#include "board/board.hpp"
#include "board/undo.hpp"
#include "move_gen/move.hpp"
#include "testing/perft.hpp"
#include <vector>
#include <chrono>
#include <string>
#include <array>
#include <iostream>

void setBenchmarkDebug(bool b);
void perftTest();
void repetitionTest();
void undoTest();