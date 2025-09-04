#pragma once

#include "board/board.hpp"
#include "bot/material_info.hpp"
#include "bot/material_info.hpp"
#include "bot/piece_tables.hpp"
#include <array>
#include <algorithm>

MaterialInfo getMaterialInfo(bool turn);
int newEvaluate(Board& b);
int kingPawnShield(bool isWhite, MaterialInfo enemyMaterial, float enemyPieceSquareScore);
int evaluatePawns(bool isWhite);
float endgamePhaseWeight(int materialCountWithoutPawns);
int mopUpEval(bool isWhite, MaterialInfo myMaterial, MaterialInfo enemyMaterial);
int countMaterial(bool isWhite);
int evaluatePieceSquareTables(bool isWhite, float endgameT);
int evaluatePieceSquareTable(const std::array<int, 64>& table, uint64_t pieces);
double clamp(float v, float min, float max);