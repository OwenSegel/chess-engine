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
    if (depth == 0) return 1;

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    uint64_t nodes = 0;
    for (Move move : moves){
        if (depth == 1){
            // castling was being counted as a capture because move.to was 0
            if (move.isShortCastle() || move.isLongCastle()) moveTypes[2]++;
            else{
                if (move.isEnPassant()) { moveTypes[0]++; moveTypes[1]++; }            
                else if (move.isPromotion()) moveTypes[3]++;
                int pieceToCapture = board.pieceAt(move.to());
                if (pieceToCapture != -1) moveTypes[0]++;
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

// returns NPS as double
double benchmarkPerft(const std::string& fen, int depth)
{
    Board board(fen);
    // printBoard(board.getBitboards());
    totalNodes = 0;

    auto start = std::chrono::high_resolution_clock::now();
    uint64_t nodes = perftCount(board, depth);
    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double> elapsed = end - start;
    return totalNodes / elapsed.count();
}

bool perftCheck(const std::string& fen, int depth, int expectedNodes, int captures, int eps, int castles, int promos)
{
    Board board(fen);
    uint64_t nodes = perft(board, depth);
    return expectedNodes == nodes && moveTypes[0] == captures && moveTypes[1] == eps
                                  && moveTypes[2] == castles && moveTypes[3] == promos;
}