#include "board.hpp"
#include "move.hpp"
#include "basic_bot.hpp"
#include "uci.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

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
    if ((abs(eval) >= (MATE_EVAL-2*depth-2))) return "#" + std::to_string((abs(eval-MATE_EVAL))/2);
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
        else if (token == "go"){
            std::vector<Move> legal;
            board.legalMoves(legal);

            if (!legal.empty()){
                auto bestMove = basicBotbestMove(board, depth);
                std::cout << "bestmove " << moveToUCI(bestMove.first) << "\n";
                std::cout << "eval " << formatEval(bestMove.second) << "\n";
            }
            else{
                std::cout << "bestmove 0000\n";
            }
        }
        else if (token == "depth"){
            std::string depthStr;
            iss >> depthStr;
            int newDepth = parseInt(depthStr);
            if (newDepth <= 0) std::cout << "depth must be a positive non-zero int\n";
            else if ((depth > 8 && board.countPieces() > 12) || (depth > 12 && board.countPieces() > 8)) std::cout << "depth too high\n";
            else depth = newDepth;
        }
        else if (token == "currdepth"){
            std::cout << "current depth - " << std::to_string(depth) << "\n";
        }
        else if (token == "quit"){
            break;
        }
    }
}