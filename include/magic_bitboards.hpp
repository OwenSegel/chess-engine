#pragma once

#include <cstdint>
#include <algorithm>
#include <array>
#include <vector>
#include <unordered_map>

void initMagicBitboards();
uint64_t bishopMoves(int sq, uint64_t allPieces, uint64_t ownPieces);
uint64_t bishopMoves(int sq, uint64_t allPieces);
uint64_t rookMoves(int sq, uint64_t allPieces, uint64_t ownPieces);
uint64_t rookMoves(int sq, uint64_t allPieces);