#include "interface/uci.hpp"
#include "board/board.hpp"
#include "move_gen/move.hpp"
#include "bot/opening_book.hpp"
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

Board board;
int depth = 100;

Move parseMove(const std::string& uci, const Board& board)
{
    int rankFrom = (uci[1] - '1');
    int rankTo   = (uci[3] - '1');

    int from = (uci[0] - 'a') + rankFrom * 8;
    int to   = (uci[2] - 'a') + rankTo * 8;

    int pieceType = board.pieceAt(from)%6;
    bool turn = board.turn();

    if ((pieceType % 6) == 0 && to == board.enPassantSquare()) return Move::EnPassant(from, to);

    if (pieceType == 5){ // king
        if (turn && from == 4 && to == 6)  return Move::ShortCastle(true);
        if (turn && from == 4 && to == 2)  return Move::LongCastle(true);
        if (!turn && from == 60 && to == 62) return Move::ShortCastle(false);
        if (!turn && from == 60 && to == 58) return Move::LongCastle(false);
    }

    Move::Type type = Move::Type::Normal;
    int promo = 0;

    if (uci.size() == 5){
        switch (uci[4]){
            case 'n': promo = 1; break;
            case 'b': promo = 2; break;
            case 'r': promo = 3; break;
            case 'q': promo = 4; break;
        }
        return Move(from, to, pieceType, Move::Type::Promotion, promo);
    }

    return Move(from, to, pieceType);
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

std::string formatEval(int eval, bool turn)
{
    if ((abs(eval) >= (MATE_SCORE-2*depth-2))) return "#" + std::to_string((abs(eval-MATE_SCORE))/2);
    int mult = turn ? -1 : 1;
    return std::to_string(eval * mult);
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

int calcTime(int wTimeMs, int btimeMs, int winc, int binc, int movesToGo)
{
    int time = board.turn() ? wTimeMs : btimeMs;
    int inc  = board.turn() ? winc    : binc;
    // std::cout << "time: " << time << "\n";
    // std::cout << "inc: " << inc << "\n";

    // If movesToGo is not specified or invalid, assume 30
    if (movesToGo <= 0) movesToGo = 30;
    // std::cout << "Moves to go: " << movesToGo << "\n";

    // Basic idea: divide time equally among remaining moves
    int timePerMove = time / movesToGo;
    // std::cout << "timePerMove: " << timePerMove << "\n";

    // Add a fraction of the increment (e.g., 50%)
    int bonus = inc / 2;
    // std::cout << "bonus: " << bonus << "\n";

    // Safety margin (e.g., 1% of total time or 50 ms, whichever is smaller)
    // int safety = std::min(50, time / 100);
    // std::cout << "safety: " << safety << "\n";

    int allocated = timePerMove + bonus;// - safety;

    // Clamp to a minimum of 1 ms
    // std::cout << "Time: " << allocated << " ms\n";
    return std::max(1, allocated);
}

void searchForTime(bool hasLimit, int ms = 0)
{

    setStopSearch(true);
    if (searchThread.joinable()) searchThread.join();  // Wait for termination
    std::vector<Move> legal;
    board.legalMoves(legal);

    if (!legal.empty()){
        setStopSearch(false);
        std::atomic<bool> searchDone;
        searchDone = false;
        searchThread = std::thread([&searchDone] {
            std::string bestMove = basicBotBestMove(board, depth);
            std::cout << "bestmove " << bestMove << "\n";
            searchDone = true;
        });
        if (hasLimit){
            auto start = std::chrono::high_resolution_clock::now();
            auto now = std::chrono::high_resolution_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
            while (!searchDone && elapsed < ms){
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                auto now = std::chrono::high_resolution_clock::now();
                elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
            }
            setStopSearch(true);
            if (searchThread.joinable()) searchThread.join();
        }
    }
    else std::cout << "bestmove 0000\n";
}

void startSearch(std::istringstream& iss)
{
    depth = 100;
    // go wtime 30000 btime 29000 winc 0 binc 0 movestogo 40
    std::string marker;
    iss >> marker;
    if (marker == "infinite") searchForTime(false);
    if (marker == "depth"){
        std::string depthStr;
        iss >> depthStr;
        depth = parseInt(depthStr);
        searchForTime(false);
    }
    else if (marker == "movetime"){
        std::string timeStr;
        iss >> timeStr;
        searchForTime(true, parseInt(timeStr));
    }
    else if (marker == "wtime"){
        int wTimeMs = 0, btimeMs = 0, winc = 0, binc = 0, movesToGo = 0;
        std::string key;
        int value;
    
        iss >> wTimeMs;

        // Now read rest of the pairs until stream ends
        while (iss >> key >> value) {
            if (key == "btime") btimeMs = value;
            else if (key == "winc") winc = value;
            else if (key == "binc") binc = value;
            else if (key == "movestogo") movesToGo = value;
            else break;
        }
        if (wTimeMs == 0) wTimeMs = 1000;
        if (btimeMs == 0) btimeMs = 1000;
        int timeForMove = calcTime(wTimeMs, btimeMs, winc, binc, movesToGo);
        // std::cout << "Time for move: " << timeForMove << "\n";
        searchForTime(true, timeForMove);
    }
}

size_t getMemoryUsageMB()
{
    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
    // ru_maxrss is in kilobytes on Linux, bytes on macOS
    return usage.ru_maxrss / (1024 * 1024);  // In MB (mac)
}

void test50(int iterations)
{
    Board b;
    for (int i = 0; i < iterations; i++){
        std::vector<Move> moves;
        b.legalMoves(moves);
        if (moves.size() == 0) break;
        Undo u;
        Move m;
        bool found = false;
        for (const Move& mv : moves){
            if (!(b.isCapture(mv) || mv.isPromotion() || mv.isEnPassant() || mv.pieceType() == 0)){
                m = mv;
                found = true;
                break;
            }
        }
        b.makeMove(m, u);
    }
    std::cout << "Halfmove clock: " << (int)b.getHalfmoveClock() << "\n";
    if (b.is50MoveRule()) std::cout << "draw\n";
    else if (b.inMate(b.turn())) std::cout << "mate\n";
    else if (b.inCheck(b.turn())) std::cout << "check\n";
    else std::cout << "none\n";
}

void uciLoop()
{
    std::string line;
    while (std::getline(std::cin, line)){
        std::istringstream iss(line);
        std::string token;
        iss >> token;
        if (token == "uci"){
            std::cout << "id name StaticBot\n";
            std::cout << "id author Owen Segel\n";
            std::cout << "uciok\n";
        }
        else if (token == "isready") std::cout << "readyok\n";
        else if (token == "ucinewgame"){ board = Board(); }
        else if (token == "perft"){
            int depth = 0;
            iss >> depth;
            auto start = std::chrono::high_resolution_clock::now();
            uint64_t nodes = perftCount(board, depth);
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> elapsed = end - start;
            double nps = nodes/elapsed.count();
            std::cout << "nodes: " << nodes << "\n";
            std::cout << "NPS: " << nps << "\n";
            std::cout << "Time Taken: " << elapsed.count() << "\n";
        }
        else if (token == "isrepetition") std::cout << (board.isDrawByRepetition() ? "" : "No ") << "Draw by Repetition Detected\n";
        else if (token == "repcount") std::cout << "Repetition Number: " << board.repNum() << "\n";
        else if (token == "zk") std::cout << "Zobrist: " << generateZobristKey(board) << "\n";
        else if (token == "position"){
            std::string posType;
            iss >> posType;
            if (posType == "startpos"){
                board = Board();  // assume default constructor = start position
                std::string movesToken;
                iss >> movesToken;
                if (movesToken == "moves"){
                    std::string moveStr;
                    while (iss >> moveStr){
                        Move m = parseMove(moveStr, board);
                        Undo u;
                        board.makeMove(m, u);
                    }
                }
            }
            else if (posType == "fen"){
                clearTT();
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
                        Undo u;
                        board.makeMove(m, u);
                    }
                }
            }
            else {
                std::cout << "Unknown position type: " << posType << "\n";
            }
        }
        else if (token == "test") { perftTest(); repetitionTest(); undoTest(); }
        else if (token == "debug") { setBenchmarkDebug(true); }
        else if (token == "fen") std::cout << board.generateFen() << "\n";
        else if (token == "f"){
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
                    Undo u;
                    board.makeMove(m, u);
                }
            }
        }
        else if (token == "go") startSearch(iss);
        else if (token == "go_eval"){
            std::string mtMarker;
            int mt = 0;
            iss >> mtMarker;
            if (mtMarker == "movetime"){
                std::string timeStr;
                iss >> timeStr;
                mt = parseInt(timeStr);
            }
            if (mt <= 0) mt = 1000;  // default to 1 second
            setStopSearch(true);
            if (searchThread.joinable()) searchThread.join();  // Wait for termination
            std::vector<Move> legal;
            board.legalMoves(legal);
            if (!legal.empty()){
                setStopSearch(false);
                std::atomic<bool> searchDone;
                searchDone = false;
                searchThread = std::thread([&searchDone] {
                    std::string fen = board.generateFen();
                    if (isPosInBook(fen)) std::cout << "bestmove " << getNextMove(fen) << " score opening\n";
                    else{
                        ScoredMove bestMove = iterativeDeepening(board, 100);
                        std::cout << "bestmove " << moveToUCI(bestMove.move) << " score " << formatEval(bestMove.eval, board.turn()) << "\n";
                    }
                    searchDone = true;
                });
                auto start = std::chrono::high_resolution_clock::now();
                auto now = std::chrono::high_resolution_clock::now();
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
                while (!searchDone && elapsed < mt){
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    auto now = std::chrono::high_resolution_clock::now();
                    elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
                }
                setStopSearch(true);
                if (searchThread.joinable()) searchThread.join();
            }
            else std::cout << "bestmove 0000 score 0\n";
        }
        else if (token == "test_50"){
            int iterations = 50;
            std::string iterStr;
            iss >> iterStr;
            int parsed = parseInt(iterStr);
            if (parsed > 0) iterations = parsed;
            test50(iterations);
        }
        else if (token == "stop"){
            setStopSearch(true);
            if (searchThread.joinable()) searchThread.join();  // Wait for termination
        }
        else if (token == "printmoves"){
            std::vector<Move> moves;
            board.legalMoves(moves);
            for (const Move& m : moves) std::cout << moveToUCI(m) << " ";
            std::cout << "\n";
        }
        else if (token == "debugon") setDebug(true);
        else if (token == "debugoff") setDebug(false);
        else if (token == "memoryusage") std::cout << getMemoryUsageMB() << " MBs\n";
        else if (token == "print") printBoard(board.getBitboards());
        else if (token == "ply") std::cout << "Current Ply: " << board.getPly() << "\n";
        else if (token == "nnue_eval") std::cout << "NNUE Static Evaluation: " << staticEvalNNUE(board) << "\n";
        else if (token == "static_eval") std::cout << "Static Evaluation: " << evaluate(board) << "\n";
        else if (token == "quit") break;
        else std::cout << "Unknown Command\n";
    }
}