#include "bot/move_ordering.hpp"
#include "bot/scored_move.hpp"
#include "bot/transposition_table.hpp"
#include "board/board.hpp"
#include <vector>
#include <array>
#include <algorithm>

const std::array<int, 12> PIECE_VALUES =
{
    100, 320, 330, 500, 900, 0,     // white: P, N, B, R, Q, K
    -100, -320, -330, -500, -900, 0 // black: p, n, b, r, q, k
};

// could cause error if over 1024 moves but it is rare
// still bad code
static std::vector<std::vector<Move>> killerMoves(1024);

std::array<std::array<int, 12>, 12> generateMVVLVA()
{
    constexpr int SCALE = 10; // Stockfish uses a multiplier, often 10

    std::array<std::array<int, 12>, 12> table{};

    for (int victim = 0; victim < 12; ++victim) {
        int victimVal = std::abs(PIECE_VALUES[victim]);
        for (int attacker = 0; attacker < 12; ++attacker) {
            int attackerVal = std::abs(PIECE_VALUES[attacker]);
            table[victim][attacker] = victimVal * SCALE - attackerVal;
        }
    }

    return table;
}
static const auto MVV_LVA_TABLE = generateMVVLVA();

void addKillerMove(const Move& move, int ply)
{
    auto& killers = killerMoves[ply];
    if (killers.size() < 2){
        killers.push_back(move);
    }
    else if (killers[0] != move && killers[1] != move){
        killers[1] = killers[0];
        killers[0] = move;
    }
}

void orderMoves(std::vector<Move>& moves, Board& board)
{

    int ply = board.getPly();
    std::vector<ScoredMove> scored;
    scored.reserve(moves.size());

    for (const auto& move : moves){
        int score = 0;

        int capturedPiece = board.pieceAt(move.to());
        int movingPiece = move.pieceType() + (board.turn() ? 6 : 0);

        if (board.isCheck(move)) score += 100;
        // MVV-LVA (Most Valuable Victim - Least Valuable Attacker)
        if (capturedPiece != -1) score += MVV_LVA_TABLE[capturedPiece][movingPiece];

        // Promotions are very valuable
        if (move.type() == Move::Type::Promotion) score += 2000 + move.promotionPiece() * 25; // Encourage queen over others

        // Castling — decent but lower priority
        if (move.isShortCastle() || move.isLongCastle()) score += 50;

        // Killer moves — only apply at non-capture, non-promotion moves
        if (capturedPiece == -1 && move.type() == Move::Type::Normal){
            const auto& killers = killerMoves[ply];
            if (!killers.empty() && move == killers[0]) score += 900;
            else if (killers.size() > 1 && move == killers[1]) score += 800;
        }

        scored.emplace_back(score, move);
    }

    std::sort(scored.begin(), scored.end());

    for (int i = 0; i < moves.size(); i++) moves[i] = scored[i].move;

}