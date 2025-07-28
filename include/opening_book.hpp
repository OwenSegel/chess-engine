#include "board.hpp"
#include "move.hpp"
#include <unordered_map>
#include <random>

void initBook();
bool isPosInBook(const std::string& fen);
std::string getNextMove(const std::string& fen);