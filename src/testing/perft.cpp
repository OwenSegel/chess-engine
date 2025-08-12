#include "testing/perft.hpp"
#include "board/board.hpp"
#include "board/undo.hpp"
#include "move_gen/move.hpp"
#include "interface/interface_helper.hpp"
#include "move_gen/precomputed_moves.hpp"
#include <vector>
#include <chrono>
#include <string>

uint64_t perft(Board& board, int depth)
{
    if (depth == 0){
        if (board.inMate(board.turn())) counts[5]++;;
        return 1;
    }

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    uint64_t nodes = 0;
    for (Move move : moves){
        if (depth == 1){
            if (board.isCheck(move)) counts[4]++;
            if (move.isShortCastle() || move.isLongCastle()) counts[2]++;
            else{
                if (move.isEnPassant()) { counts[0]++; counts[1]++; }            
                else if (move.isPromotion()) counts[3]++;
                int pieceToCapture = board.pieceAt(move.to());
                if (pieceToCapture != -1) counts[0]++;
            }
        }
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);
        nodes += perft(board, depth - 1);
        board.unmakeMove(move, undo);
    }
    return nodes;

}

uint64_t perftCount(Board& board, int depth)
{

    totalNodes++;
    if (depth == 0) return 1;

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    uint64_t nodes = 0;
    for (Move& move : moves){
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);
        nodes += perftCount(board, depth - 1);
        board.unmakeMove(move, undo);
    }
    return nodes;

}

// returns NPS
double perftNPS(Board b, int depth)
{
    totalNodes = 0;
    auto start = std::chrono::high_resolution_clock::now();
    perftCount(b, depth);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    double nps = totalNodes/elapsed.count();
    return nps;
}

std::array<int, 6> perftTest(Board b, int depth)
{
    counts.fill(0);
    perft(b, depth);
    return counts;
}