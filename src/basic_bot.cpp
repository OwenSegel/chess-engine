#include "board.hpp"
#include "move.hpp"
#include "basic_bot.hpp"
#include "move_ordering.hpp"
#include "scored_move.hpp"
#include "precomputed_moves.hpp"
#include "transposition_table.hpp"
#include "uci.hpp"
#include "opening_book.hpp"
#include <vector>
#include <limits>
#include <algorithm>
#include <string>
#include <array>
#include <iostream>

static int nodesEvaluated = 0;
static int originalDepth = 6;
static TranspositionTable tt;
static std::atomic<bool> stopSearch;

const std::array<int, 12> PIECE_VALUES = {
    100, 320, 330, 500, 900, 0,     // white: P, N, B, R, Q, K
    -100, -320, -330, -500, -900, 0 // black: p, n, b, r, q, k
};

const std::array<int, 64> PST_PAWN =
{
    0,   0,   0,   0,   0,   0,   0,   0,
   50,  50,  50,  50,  50,  50,  50,  50,
   10,  10,  20,  30,  30,  20,  10,  10,
    5,   5,  10,  25,  25,  10,   5,   5,
    0,   0,   0,  20,  20,   0,   0,   0,
    5,  -5, -10,   0,   0, -10,  -5,   5,
    50,  25,  10, -20, -20,  10,  25,   50,
    0,   0,   0,   0,   0,   0,   0,   0
};
const std::array<int, 64> PST_KNIGHT =
{
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20,   0,   5,   5,   0, -20, -40,
    -30,   5,  10,  15,  15,  10,   5, -30,
    -30,   0,  15,  20,  20,  15,   0, -30,
    -30,   5,  15,  20,  20,  15,   5, -30,
    -30,   0,  10,  15,  15,  10,   0, -30,
    -40, -20,   0,   0,   0,   0, -20, -40,
    -50, -100, -30, -30, -30, -30, -100, -50
};
const std::array<int, 64> PST_BISHOP =
{
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -10,   0,   5,  10,  10,   5,   0, -10,
    -10,   5,   5,  10,  10,   5,   5, -10,
    -10,   0,  10,  10,  10,  10,   0, -10,
    -10,  10,  10,  10,  10,  10,  10, -10,
    -10,   5,   0,   0,   0,   0,   5, -10,
    -20, -10, -30, -10, -10, -30, -10, -20
};
const std::array<int, 64> PST_ROOK =
{
    0,   0,   0,   0,   0,   0,   0,   0,
    5,  10,  10,  10,  10,  10,  10,   5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
    0,   0,   0,   5,   5,   0,   0,   0
};
const std::array<int, 64> PST_QUEEN =
{
    -20, -10, -10,  -5,  -5, -10, -10, -20,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -10,   0,   5,   5,   5,   5,   0, -10,
     -5,   0,   5,   5,   5,   5,   0,  -5,
      0,   0,   5,   5,   5,   5,   0,  -5,
    -10,   5,   5,   5,   5,   5,   0, -10,
    -10,   0,   5,   0,   0,   0,   0, -10,
    -20, -10, -10,  -5,  -5, -10, -10, -20
};
const std::array<int, 64> PST_KING_MID =
{
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -20, -30, -30, -40, -40, -30, -30, -20,
    -10, -20, -20, -20, -20, -20, -20, -10,
    -100,  -100,   -100,   -100,   -100,   -100,  -100,  -100,
     60,  100,  120,   40,   0,  40,  120,  80
};
const std::array<int, 64> PST_KING_END = {
    -50, -40, -30, -20, -20, -30, -40, -50,
    -30, -20, -10,   0,   0, -10, -20, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -30,   0,   0,   0,   0, -30, -30,
    -50, -30, -30, -30, -30, -30, -30, -50
};
const std::array<const std::array<int, 64>, 5> PST_TABLES = { PST_PAWN, PST_KNIGHT, PST_BISHOP, PST_ROOK, PST_QUEEN };

// OLD
// static std::array<int, 12> pieceValues = {1, 3, 3, 5, 9, 0, -1, -3, -3, -5, -9, 0};

// double oldEval(const Board& board)
// {
//     auto& bitboards = board.getBitboards();
//     uint64_t moves = kingMoves(board.findKing(board.turn()));
//     double add = __builtin_popcountll(board.ownPieces() & moves) * 0.3;
//     double addBishopPair = (__builtin_popcountll(bitboards[7]) - __builtin_popcountll(bitboards[2])) * 0.5;
//     double addPawn = 0;
//     FOR_EACH_BIT(bitboards[0], square) { addPawn += abs(square%8-7)*0.1; }
//     FOR_EACH_BIT(bitboards[6], square) { addPawn += abs(square%8-7)*(-0.1); }
//     FOR_EACH_BIT(bitboards[1], square) { if ((square >> 3) == 0) addPawn -= 1.5; }
//     FOR_EACH_BIT(bitboards[6], square) { if ((square >> 3) == 7) addPawn += 1.5; }
//     FOR_EACH_BIT(bitboards[2], square) { if ((square >> 3) == 0) addPawn -= 1.5; }
//     FOR_EACH_BIT(bitboards[7], square) { if ((square >> 3) == 7) addPawn += 1.5; }
//     double materialValue = 0;
//     for (int i = 0; i < 5; i++) materialValue += pieceValues[i] * __builtin_popcountll(bitboards[i]);
//     for (int i = 6; i < 11; i++) materialValue += pieceValues[i] * __builtin_popcountll(bitboards[i]);
//     return (add + addPawn + addBishopPair + materialValue) * (board.turn() ? 1 : -1);
// }

int mirror(int sq) { return sq ^ 56; }
int evaluate(const Board& board)
{
    auto& bitboards = board.getBitboards();
    int eval = 0;
    for (int i = 0; i < 5; i++) FOR_EACH_BIT(bitboards[i], sq) eval += PST_TABLES[i][sq] + PIECE_VALUES[i];
    for (int i = 6; i < 11; i++) FOR_EACH_BIT(bitboards[i], sq) eval += PST_TABLES[i-6][mirror(sq)] + PIECE_VALUES[i];

    int totalPhase = 24; // Total phase value: 4 rooks + 4 knights/bishops + 1 queen each side
    int phase = totalPhase;

    if (bitboards[4] != 0) phase -= 4;               // queen
    if (bitboards[10] != 0) phase -= 4;              // queen
    phase -= 2 * __builtin_popcountll(bitboards[3]); // rooks
    phase -= 2 * __builtin_popcountll(bitboards[9]); // rooks
    phase -= __builtin_popcountll(bitboards[2]);     // bishops
    phase -= __builtin_popcountll(bitboards[8]);     // bishops
    phase -= __builtin_popcountll(bitboards[1]);     // knights
    phase -= __builtin_popcountll(bitboards[7]);     // knights

    int kingSquare = board.findKing(true);
    int mgScore = PST_KING_MID[kingSquare];
    int egScore = PST_KING_END[kingSquare];
    int kingScore = (mgScore * phase + egScore * (totalPhase - phase)) / totalPhase;

    kingSquare = board.findKing(false);
    mgScore = PST_KING_MID[kingSquare];
    egScore = PST_KING_END[kingSquare];
    kingScore += (mgScore * phase + egScore * (totalPhase - phase)) / totalPhase;

    // add king score
    return (eval + kingScore) * (board.turn() ? 1 : -1);
}

int quiescence(Board& board, std::vector<Move>& moves, int alpha, int beta, int ply)
{
    if (stopSearch) return 0;

    if (moves.empty()){
        if (board.inCheck(board.turn())) return -MATE_SCORE + ply + 1;
        return 0;
    }

    int stand_pat = evaluate(board);

    if (stand_pat >= beta) return beta;
    if (alpha < stand_pat) alpha = stand_pat;

    for (const Move& move : moves){

        if (!(board.isCapture(move) || /*board.isCheck(move) ||*/ move.isPromotion())) continue;

        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);

        std::vector<Move> nextMoves;
        nextMoves.reserve(40);
        board.legalMoves(nextMoves);
        int score = -quiescence(board, nextMoves, -beta, -alpha, ply + 1);

        board.unmakeMove(move, undo);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    return alpha;

}

int negamax(Board& board, int depth, double alpha, double beta, int ply)
{
    if (stopSearch) return 0;
    nodesEvaluated++;

    // if (depth >= 3 && !board.inCheck(board.turn()) && !board.isEndgame()){
    //     // Perform a null move
    //     board.nullMove();  // Assume you have this method to skip a move (i.e., switch side, update hash)
    
    //     int R = 2;  // Null move reduction depth
    //     double nullEval = -negamax(board, depth - R - 1, -beta, -beta + 1, ply + 1);
    
    //     board.nullMove();
    
    //     if (nullEval >= beta) {
    //         return beta;  // Prune
    //     }
    // }

    uint64_t key = generateZobristKey(board);

    if (TTEntry* entry = tt.getEntry(key)){
        if (entry->depth() >= depth) {
            if (entry->flag() == TTEntry::Flag::EXACT) return entry->eval;
            else if (entry->flag() == TTEntry::Flag::LOWERBOUND) alpha = std::max(alpha, entry->eval);
            else if (entry->flag() == TTEntry::Flag::UPPERBOUND) beta = std::min(beta, entry->eval);

            if (alpha >= beta) return entry->eval;
        }
    }

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    if (moves.empty()){
        if (board.inCheck(board.turn())) return -MATE_SCORE + ply + 1;
        return 0;
    }

    if (depth == 0) return quiescence(board, moves, alpha, beta, ply);

    orderMoves(moves, board);

    double bestEval = MIN_EVAL;
    Move bestMove;

    for (const Move& move : moves){
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);

        double eval = -negamax(board, depth - 1, -beta, -alpha, ply+1);

        board.unmakeMove(move, undo);

        if (eval > bestEval) { bestMove = move; bestEval = std::max(eval, bestEval); }
        alpha = std::max(alpha, eval);

        if (alpha >= beta){
            if (undo.capturedPiece == -1 && move.type() == Move::Type::Normal) addKillerMove(move, ply);
            break;
        }
    }

    uint8_t flag;
    if (bestEval <= alpha) flag = TTEntry::Flag::UPPERBOUND;
    else if (bestEval >= beta) flag = TTEntry::Flag::LOWERBOUND;
    else flag = TTEntry::Flag::EXACT;

    tt.putEntry(key, bestEval, depth, flag, bestMove);

    return bestEval;

}

ScoredMove iterativeDeepening(Board& board, int maxDepth)
{

    ScoredMove bestMove;
    nodesEvaluated = 0;
    int ply = board.getPly();

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    std::vector<ScoredMove> thisOrder;
    thisOrder.reserve(moves.size());
    for (int i = 0; i < moves.size(); i++) thisOrder.emplace_back(0, moves[i]);
    std::vector<ScoredMove> nextOrder;
    nextOrder.reserve(moves.size());

    for (int depth = 1; depth <= maxDepth; depth++){

        originalDepth = depth;

        for (const ScoredMove& sm : thisOrder){

            Undo undo;
            board.createUndo(undo);
            undo.capturedPiece = board.makeMove(sm.move);

            double eval = -negamax(board, depth - 1, MIN_EVAL, MAX_EVAL, 1);

            board.unmakeMove(sm.move, undo);
            if (!stopSearch) nextOrder.emplace_back(eval, sm.move);

        }

        if (!stopSearch){
            std::sort(nextOrder.begin(), nextOrder.end());
            std::swap(thisOrder, nextOrder);
            nextOrder.clear();
            if (thisOrder.size() != 0) bestMove = thisOrder[0];
            // std::cout << "Depth " << depth << ": best move = ";
            // printMove(bestMove.move, board.isCapture(bestMove.move));
            // std::cout << " eval = " << bestMove.eval << "\n";
            if (abs(bestMove.eval) >= (MATE_SCORE - depth - 1)) return bestMove;
        }
        else return thisOrder[0];

    }

    return bestMove;
}

// returns UCI
std::string basicBotBestMove(Board& board, int maxDepth)
{
    std::string fen = board.generateFen();
    if (isPosInBook(fen)) return getNextMove(fen);
    // else std::cout << "pos not in book\n";
    // auto start = std::chrono::high_resolution_clock::now();
    ScoredMove sm = iterativeDeepening(board, maxDepth);
    // printMove(sm.move, board.isCapture(sm.move));
    // std::cout << moveToUCI(sm.move) << "\n";
    std::string m;
    if (sm.move.isCastle()){
        int startingRank = board.turn() ? 1 : 8;
        if (sm.move.isShortCastle()) m = "e" + std::to_string(startingRank) + "g" + std::to_string(startingRank);
        else m = "e" + std::to_string(startingRank) + "c" + std::to_string(startingRank);
    }
    else m = moveToUCI(sm.move);

    // auto end = std::chrono::high_resolution_clock::now();
    // std::chrono::duration<double> elapsed = end - start;
    // std::cout << "Time Taken: " << elapsed.count() << " seconds\n";
    return m;
}

double benchmark(std::string fen, int depth)
{
    Board board(fen);
    auto start = std::chrono::high_resolution_clock::now();
    basicBotBestMove(board, depth);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    return nodesEvaluated/elapsed.count();
}

void setStopSearch(bool b) { stopSearch = b; }