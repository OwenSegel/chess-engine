#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>

void initBook();
bool isPosInBook(const std::string& fen);
std::string getNextMove(const std::string& fen);