#include "board.hpp"
#include "move.hpp"
#include "basic_bot.hpp"
#include "scored_move.hpp"
#include "uci.hpp"
#include "perft.hpp"
#include "transposition_table.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <thread>

Board board;
int depth = 6;

Move parseMove(const std::string& uci, const Board& board)
{
    int from = (uci[0] - 'a') + (uci[1] - '1') * 8;
    int to = (uci[2] - 'a') + (uci[3] - '1') * 8;
    int pieceType = board.pieceAt(from);
    Move::Type type = Move::Type::Normal;

    int promo = 0;
    if (uci.size() == 5){
        switch (uci[4]){
            case 'n': promo = 1; break;
            case 'b': promo = 2; break;
            case 'r': promo = 3; break;
            case 'q': promo = 4; break;
        }
        type = Move::Type::Promotion;
    }

    return Move(from, to, pieceType, type, promo);
}

std::string moveToUCI(const Move& move)
{
    int from = move.from();
    int to = move.to();

    std::string uci;
    uci += 'a' + (from % 8);
    uci += '1' + (from / 8);
    uci += 'a' + (to % 8);
    uci += '1' + (to / 8);

    if (move.type() == Move::Type::Promotion){
        switch (move.promotionPiece()){
            case 1: uci += 'n'; break;
            case 2: uci += 'b'; break;
            case 3: uci += 'r'; break;
            case 4: uci += 'q'; break;
        }
    }

    return uci;
}

std::string formatEval(int eval)
{
    if ((abs(eval) >= (MATE_SCORE-2*depth-2))) return "#" + std::to_string((abs(eval-MATE_SCORE))/2);
    return std::to_string(eval);
}

int parseInt(const std::string& s)
{

    int i = 0;
    while (i < s.size() && std::isspace(s[i])) i++;  // Skip leading spaces

    if (i == s.size() || s[i] == '-' || s[i] == '+') return -1;

    int result = 0;
    for (; i < s.size(); ++i){
        if (!std::isdigit(s[i])) return -1;
        result = result * 10 + (s[i] - '0');
    }

    return result;

}

static std::thread searchThread;

void uciLoop()
{
    std::string line;
    while (std::getline(std::cin, line)){
        std::istringstream iss(line);
        std::string token;
        iss >> token;

        if (token == "uci"){
            std::cout << "id name Engine\n";
            std::cout << "id author Owen Segel\n";
            std::cout << "uciok\n";
        }
        else if (token == "isready"){
            std::cout << "readyok\n";
        }
        else if (token == "ucinewgame"){
            board = Board();
        }
        else if (token == "position"){
            std::string posType;
            iss >> posType;
            if (posType == "startpos"){
                board = Board();  // assume default constructor = start position
                std::string movesToken;
                iss >> movesToken;
                if (movesToken == "moves"){
                    std::string moveStr;
                    while (iss >> moveStr) {
                        Move m = parseMove(moveStr, board);
                        board.makeMove(m);
                    }
                }
            }
            else if (posType == "fen"){
                std::string fen;
                std::string word;
                for (int i = 0; i < 6; ++i){
                    iss >> word;
                    fen += word + " ";
                }
                board = Board(fen);
                std::string next;
                iss >> next;
                if (next == "moves"){
                    std::string moveStr;
                    while (iss >> moveStr){
                        Move m = parseMove(moveStr, board);
                        board.makeMove(m);
                    }
                }
            }
        }
        else if (token == "benchmark"){
            std::string benchmarkType;
            iss >> benchmarkType;
            if (benchmarkType == "engine"){
                std::cout << "\nengine benchmark start\n";
                int p = 0;
                double npsTotal = 0;
                auto startTime = std::chrono::high_resolution_clock::now();
                p++; npsTotal+=benchmarkPerft("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 6);
                p++; npsTotal+=benchmarkPerft("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -", 5);
                p++; npsTotal+=benchmarkPerft("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 6);
                p++; npsTotal+=benchmarkPerft("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 5);
                p++; npsTotal+=benchmarkPerft("r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", 5);
                auto endTime = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> elapsed = endTime - startTime;
                std::cout << "Average NPS: " << (npsTotal/p);
                std::cout << ", Total Time: " << elapsed.count() << " seconds\n\n";
            }
            else if (benchmarkType == "bot"){
                std::cout << "\nbot benchmark start\n";
                std::array<std::string, 5> fens = 
                {
                    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -",
                    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
                    "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
                    "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10"
                };
                int numPositions = fens.size();
                double totalNPS = 0;
                auto startTime = std::chrono::high_resolution_clock::now();
                for (std::string fen : fens) { totalNPS += benchmark(fen, depth); }
                auto endTime = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> elapsed = endTime - startTime;
                std::cout << "Average NPS: " << (totalNPS/numPositions);
                std::cout << ", Total Time: " << elapsed.count() << " seconds\n\n";
            }
        }
        else if (token == "go"){
            std::vector<Move> legal;
            board.legalMoves(legal);

            if (!legal.empty()){
                setStopSearch(false);
                searchThread = std::thread([] {
                    Move best = basicBotBestMove(board, 100).move;
                    std::cout << "bestmove " << moveToUCI(best) << "\n";
                });
            }
            else std::cout << "bestmove 0000\n";
        }
        else if (token == "stop"){
            setStopSearch(true);
            if (searchThread.joinable()) searchThread.join();  // Wait for termination
        }
        else if (token == "print") printBoard(board.getBitboards());
        else if (token == "depth"){
            std::string depthStr;
            iss >> depthStr;
            int newDepth = parseInt(depthStr);
            if (newDepth <= 0) std::cout << "depth must be a positive non-zero int\n";
            // else if ((newDepth > 8 && board.countPieces() > 12) || (newDepth > 12 && board.countPieces() > 8)) std::cout << "depth too high\n";
            else depth = newDepth;
            std::cout << "current depth: " << depth << "\n";
        }
        else if (token == "currdepth"){
            std::cout << "current depth - " << std::to_string(depth) << "\n";
        }
        else if (token == "quit"){
            break;
        }
    }
}