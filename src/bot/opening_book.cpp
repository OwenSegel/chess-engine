#include "bot/opening_book.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>

std::unordered_map<std::string, std::pair<std::string, float>> parseOpeningBook(const std::string& filename)
{
    std::unordered_map<std::string, std::pair<std::string, float>> localBook;
    std::ifstream file(filename);
    if (!file) {
        std::cerr << "Failed to open file.\n";
        return localBook;
    }

    std::string line;
    std::string currentFEN;
    std::vector<std::pair<std::string, int>> tempMoves;

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        if (line.rfind("pos ", 0) == 0) {
            // Save previous block
            if (!currentFEN.empty() && !tempMoves.empty()) {
                int total = 0;
                for (const auto& [_, w] : tempMoves) total += w;

                // Pick highest-weighted move
                auto best = *std::max_element(tempMoves.begin(), tempMoves.end(),
                                              [](const auto& a, const auto& b) {
                                                  return a.second < b.second;
                                              });
                float prob = static_cast<float>(best.second) / total;
                localBook[currentFEN] = {best.first, prob};
                tempMoves.clear();
            }

            currentFEN = line.substr(4); // Strip "pos "
        } else {
            std::istringstream iss(line);
            std::string move;
            int weight;
            if (iss >> move >> weight)
                tempMoves.emplace_back(move, weight);
        }
    }

    // Add final block
    if (!currentFEN.empty() && !tempMoves.empty()) {
        int total = 0;
        for (const auto& [_, w] : tempMoves) total += w;

        auto best = *std::max_element(tempMoves.begin(), tempMoves.end(),
                                      [](const auto& a, const auto& b) {
                                          return a.second < b.second;
                                      });
        float prob = static_cast<float>(best.second) / total;
        localBook[currentFEN] = {best.first, prob};
    }
    return localBook;
}

static const std::unordered_map<std::string, std::pair<std::string, float>> book = parseOpeningBook("books/book.txt");

bool isPosInBook(const std::string& fen) { return book.find(fen) != book.end(); }

std::string getNextMove(const std::string& fen)
{
    auto it = book.find(fen);
    if (it != book.end()) return it->second.first; // return the UCI move string
    return ""; // empty string if not found
}