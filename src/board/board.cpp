#include "board/board.hpp"
#include "board/undo.hpp"
#include "move_gen/move.hpp"
#include "move_gen/move_generation.hpp"
#include "bot/transposition_table.hpp"
#include <array>
#include <cstdint>
#include <vector>
#include <sstream>

static constexpr int rows = 8;
static constexpr int cols = 8;
static constexpr int kingOffset = 56;

static constexpr int beforeCastleKingIdx = 4;

static constexpr int beforeShortCastleRookIdx = 7;
static constexpr int afterShortCastleKingIdx = 6;
static constexpr int afterShortCastleRookIdx = 5;

static constexpr int beforeLongCastleRookIdx = 0;
static constexpr int afterLongCastleKingIdx = 2;
static constexpr int afterLongCastleRookIdx = 3;

static constexpr uint64_t shortCastleUnattackedMask = 0b111ULL << 4;
static constexpr uint64_t longCastleUnattackedMask = 0b111ULL << 2;

static constexpr std::array<char, 12> pieceChars =
{
    'P', 'N', 'B', 'R', 'Q', 'K',  // White pieces
    'p', 'n', 'b', 'r', 'q', 'k'   // Black pieces
};

// Default constructor
// Starting position
Board::Board()
{

    // WHITE: 0 -> Pawn, 1 -> Knight, 2 -> Bishop, 3 -> Rook, 4 -> Queen, 5 -> King
    // +6 to idx for black pieces
    bitboards[0] = 0xFFULL << cols;
    bitboards[1] = 0b1000010ULL;
    bitboards[2] = 0b100100ULL;
    bitboards[3] = 0b10000001ULL;
    bitboards[4] = 0b1000ULL;
    bitboards[5] = 0b10000ULL;

    bitboards[6] = bitboards[0] << (cols * 5);
    bitboards[7] = bitboards[1] << (cols * 7);
    bitboards[8] = bitboards[2] << (cols * 7);
    bitboards[9] = bitboards[3] << (cols * 7);
    bitboards[10] = bitboards[4] << (cols * 7);
    bitboards[11] = bitboards[5] << (cols * 7);

    epSquare = -1;
    canCastleShortWhite_ = true;
    canCastleLongWhite_ = true;
    canCastleShortBlack_ = true;
    canCastleLongBlack_ = true;

    whiteTurn = true;
    initPieceAtSquare();
    currentZK = generateZobristKey(*this);
    prevPositions[currentZK]++;
    ply = 0;

}

void Board::initPieceAtSquare()
{
    pieceAtSquare.fill(-1);
    for (int i = 0; i < 64; i++) for (int x = 0; x < 12; x++) if (bitboards[x] & (1ULL << i)) pieceAtSquare[i] = x;
}

Board::Board(std::string fen)
{

    bitboards.fill(0ULL); // clear all boards
    epSquare = -1;

    std::istringstream iss(fen);
    std::string boardPart, activeColor, castling, ep;
    iss >> boardPart >> activeColor >> castling >> ep;

    int square = 56;  // a8
    for (char c : boardPart){
        if (c == '/') square -= 16; // go down a rank
        else if (isdigit(c)) square += (c - '0'); // skip empty squares
        else{
            int idx = pieceToBitboardIdx(c);
            if (idx != -1) bitboards[idx] |= (1ULL << square);
            square++;
        }
    }

    whiteTurn = (activeColor == "w");

    canCastleShortWhite_ = castling.find('K') != std::string::npos;
    canCastleLongWhite_  = castling.find('Q') != std::string::npos;
    canCastleShortBlack_ = castling.find('k') != std::string::npos;
    canCastleLongBlack_  = castling.find('q') != std::string::npos;

    if (ep != "-" && ep.size() == 2) {
        int file = ep[0] - 'a';
        int rank = ep[1] - '1';
        epSquare = rank * 8 + file;
    } else {
        epSquare = -1;
    }
    initPieceAtSquare();
    currentZK = generateZobristKey(*this);
    prevPositions[currentZK]++;
    ply = 0;
}

int Board::pieceToBitboardIdx(char c)
{
    switch (c) {
        case 'P': return 0;
        case 'N': return 1;
        case 'B': return 2;
        case 'R': return 3;
        case 'Q': return 4;
        case 'K': return 5;
        case 'p': return 6;
        case 'n': return 7;
        case 'b': return 8;
        case 'r': return 9;
        case 'q': return 10;
        case 'k': return 11;
        default: return -1;
    }
}

std::string Board::generateFen() const
{

    std::stringstream fen;

    // 1) Piece placement
    for (int rank = 7; rank >= 0; --rank){
        int emptyCount = 0;
        for (int file = 0; file < 8; ++file){
            int sq = rank * 8 + file;
            int piece = pieceAtSquare[sq];
            if (piece == -1) { // empty square
                ++emptyCount;
            } else {
                if (emptyCount > 0) {
                    fen << emptyCount;
                    emptyCount = 0;
                }
                fen << pieceChars[piece];
            }
        }
        if (emptyCount > 0) {
            fen << emptyCount;
        }
        if (rank > 0) fen << '/';
    }

    // 2) Active color
    fen << ' ' << (whiteTurn ? 'w' : 'b') << ' ';

    // 3) Castling availability
    std::string castling;
    if (canCastleShortWhite_) castling += 'K';
    if (canCastleLongWhite_)  castling += 'Q';
    if (canCastleShortBlack_) castling += 'k';
    if (canCastleLongBlack_)  castling += 'q';    
    if (castling.empty()) castling = "-";
    fen << castling << ' ';

    // 4) En passant target square
    // if (epSquare == -1){
        fen << "-";
    // }
    // else {
    //     // Convert epSquare (0..63) to algebraic notation
    //     char file = 'a' + (epSquare % 8);
    //     char rank = '1' + (epSquare / 8);
    //     fen << file << rank << ' ';
    // }

    // // 5) Halfmove clock (optional, set 0 if you don't track)
    // fen << "0 ";

    // // 6) Fullmove number (optional, calculate from ply)
    // fen << (ply / 2 + 1);

    return fen.str();
}

void Board::flipSides()
{

    for (int i = 0; i < 12; i++) bitboards[i] = 0;
    // 1. Swap pieces on each square
    for (int sq = 0; sq < 64; sq++){
        int piece = pieceAt(sq);
        if (piece == -1) continue;  // empty square

        int pieceType = piece % 6; // 0..5
        bool isWhite = (piece < 6);

        int flippedPiece = isWhite ? pieceType + 6 : pieceType; // flip color

        bitboards[flippedPiece] ^= 1ULL << (sq ^ 56);
        // setPieceAt(sq, flippedPiece);
    }
    initPieceAtSquare();

    // 2. Flip side to move
    whiteTurn = !whiteTurn;

    // 3. Swap castling rights
    // Suppose castling rights are stored as bitflags:
    // whiteShort, whiteLong, blackShort, blackLong
    int castlingRights = getCastlingRights();
    bool wShort = castlingRights & 0b1;
    bool wLong  = castlingRights & 0b10;
    bool bShort = castlingRights & 0b100;
    bool bLong  = castlingRights & 0b1000;

    castlingRights = 0;
    if (wShort) castlingRights |= 0b100;
    if (wLong)  castlingRights |= 0b1000;
    if (bShort) castlingRights |= 0b1;
    if (bLong)  castlingRights |= 0b10;

    canCastleShortWhite_ = (castlingRights & 0b1) != 0;
    canCastleLongWhite_  = (castlingRights & 0b10) != 0;
    canCastleShortBlack_ = (castlingRights & 0b100) != 0;
    canCastleLongBlack_  = (castlingRights & 0b1000) != 0;

    // 4. Flip en passant square if exists
    if (epSquare != -1) {
        int file = epSquare % 8;
        int rank = epSquare / 8;
        // Mirror rank across the board
        int flippedRank = 7 - rank;
        epSquare = flippedRank * 8 + file;
    }
}

void Board::legalMoves(std::vector<Move>& moves)
{
    moves.reserve(218);
    generateMoves(*this, whiteTurn, moves);
    checkLegalMoves(moves);
}

void Board::legalCapturesAndPromos(std::vector<Move>& moves)
{
    generateCaptures(*this, whiteTurn, moves);
    checkLegalMoves(moves);
}

void Board::checkLegalMoves(std::vector<Move>& moves)
{
    // makes it O(n) instead of O(n^2)
    moves.erase(std::remove_if(moves.begin(), moves.end(),
    [this](const Move& move){

        if (move.isShortCastle()) return !checkCastleLegality(true);
        else if (move.isLongCastle()) return !checkCastleLegality(false);

        Undo undo;
        undo.epSquare = epSquare;
        undo.canCastleShortWhite = canCastleShortWhite_;
        undo.canCastleLongWhite  = canCastleLongWhite_;
        undo.canCastleShortBlack = canCastleShortBlack_;
        undo.canCastleLongBlack  = canCastleLongBlack_;
        undo.capturedPiece = bareMakeMove(move);

        int kingSq = findKing(!whiteTurn);
        bool kingAttacked = isSquareAttacked(*this, whiteTurn, kingSq);

        bareUnmakeMove(move, undo);
        return kingAttacked;

    }), moves.end());

}

bool Board::checkCastleLegality(bool isShortCastle) const
{
    int offset = whiteTurn ? 0 : kingOffset;
    uint64_t castlingPath = (isShortCastle ? shortCastleUnattackedMask : longCastleUnattackedMask) << offset;
    FOR_EACH_BIT(castlingPath, sq) if (isSquareAttacked(*this, !whiteTurn, sq)) return false;
    return true;
}

bool Board::isCheck(const Move& move)
{
    Undo undo;
    undo.epSquare = epSquare;
    undo.canCastleShortWhite = canCastleShortWhite_;
    undo.canCastleLongWhite  = canCastleLongWhite_;
    undo.canCastleShortBlack = canCastleShortBlack_;
    undo.canCastleLongBlack  = canCastleLongBlack_;
    undo.capturedPiece = bareMakeMove(move);

    int kingSq = findKing(whiteTurn);
    bool kingAttacked = isSquareAttacked(*this, !whiteTurn, kingSq);

    bareUnmakeMove(move, undo);
    return kingAttacked;
}

bool Board::isCapture(const Move& move)
{
    return pieceAtSquare[move.to()] != -1 || move.isEnPassant();
}

bool Board::inCheck(bool turn) const
{
    int kingSq = findKing(turn);
    return isSquareAttacked(*this, !turn, kingSq);
}

// wrong if turn != whiteTurn
bool Board::inMate(bool turn)
{
    std::vector<Move> moves;
    moves.reserve(40);
    legalMoves(moves);
    return inCheck(turn) && moves.size() == 0;
}

bool Board::inStalemate(bool turn)
{
    std::vector<Move> moves;
    moves.reserve(40);
    legalMoves(moves);
    return !inCheck(turn) && moves.size() == 0;
}

bool Board::isInsufficientMaterial() const
{

    // Check for any pawns, rooks, or queens on the board (can checkmate with them only)
    if (bitboards[0] | bitboards[3] | bitboards[4] | bitboards[6] | bitboards[9] | bitboards[10])
        return false;

    // Count remaining minor pieces
    int whiteKnights = __builtin_popcountll(bitboards[1]);
    int blackKnights = __builtin_popcountll(bitboards[7]);
    int whiteBishops = __builtin_popcountll(bitboards[2]);
    int blackBishops = __builtin_popcountll(bitboards[8]);

    int totalKnights = whiteKnights + blackKnights;
    int totalBishops = whiteBishops + blackBishops;

    if (totalKnights == 0 && totalBishops == 0) return true;

    if (totalKnights == 1 && totalBishops == 0) return true;
    if (totalKnights == 0 && totalBishops == 1) return true;

    // King + bishop vs King + bishop (same-colored bishops)
    if (totalKnights == 0 && totalBishops == 2){
        // Get square colors of bishops
        int whiteSq = __builtin_ctzll(bitboards[2]);
        int blackSq = __builtin_ctzll(bitboards[8]);
        bool whiteDark = (whiteSq / 8 + whiteSq % 8) % 2 == 1;
        bool blackDark = (blackSq / 8 + blackSq % 8) % 2 == 1;
        return whiteDark == blackDark;
    }

    return false;
}

bool Board::isDrawByRepetition() { return prevPositions[currentZK] >= 3; }

// bool Board::is50MoveRule() const
// {
//     return halfmoveClock >= 100;
// }

bool Board::isDraw()
{
    return isInsufficientMaterial() /*|| is50MoveRule()*/ || isDrawByRepetition();
}

bool Board::isGameOver()
{
    std::vector<Move> moves;
    moves.reserve(40);
    legalMoves(moves);
    // shortened instead of calling inMate() and inStalemate()
    return moves.size() == 0 || isInsufficientMaterial() || isDrawByRepetition();
}

int Board::repNum() { return prevPositions[currentZK]; }

int Board::findKing(bool whiteKing) const
{
    int idx = whiteKing ? 5 : 11;
    uint64_t kingBB = bitboards[idx];
    return kingBB ? __builtin_ctzll(kingBB) : -1;
}

bool Board::isEndgame() const
{

    if (__builtin_popcountll(bitboards[4]) != 0 || __builtin_popcountll(bitboards[10]) != 0) return false;

    int totalMaterial = 0;
    for (int i = 0; i < 4; i++) totalMaterial += __builtin_popcountll(bitboards[i]);
    for (int i = 6; i < 10; i++) totalMaterial += __builtin_popcountll(bitboards[i]);

    return totalMaterial <= 4;

}

void Board::nullMove() { whiteTurn = !whiteTurn; }

void Board::makeMove(const Move& move, Undo& undo)
{
    undo.epSquare = epSquare;
    undo.canCastleShortWhite = canCastleShortWhite_;
    undo.canCastleLongWhite  = canCastleLongWhite_;
    undo.canCastleShortBlack = canCastleShortBlack_;
    undo.canCastleLongBlack  = canCastleLongBlack_;
    undo.capturedPiece = bareMakeMove(move);
    currentZK = generateZobristKey(*this);
    prevPositions[currentZK]++;
}

void Board::makeMoveNoRepetition(const Move& move, Undo& undo)
{
    undo.epSquare = epSquare;
    undo.canCastleShortWhite = canCastleShortWhite_;
    undo.canCastleLongWhite  = canCastleLongWhite_;
    undo.canCastleShortBlack = canCastleShortBlack_;
    undo.canCastleLongBlack  = canCastleLongBlack_;
    undo.capturedPiece = bareMakeMove(move);
}

// returns index of captured piece
int Board::bareMakeMove(const Move& move)
{

    int savedEPsquare = epSquare;
    epSquare = -1;
    int capturedPiece = -1;

    switch (move.type()){
        case Move::Type::ShortCastle: castle(afterShortCastleKingIdx, beforeShortCastleRookIdx, afterShortCastleRookIdx); break;
        case Move::Type::LongCastle: castle(afterLongCastleKingIdx, beforeLongCastleRookIdx, afterLongCastleRookIdx); break;
        case Move::Type::EnPassant:
            capturedPiece = whiteTurn ? 6 : 0;
            enPassant(move.from(), savedEPsquare);
            // halfmoveClock = 0;
            break;
        case Move::Type::Promotion: capturedPiece = promote(move.from(), move.to(), move.promotionPiece()); /*halfmoveClock = 0;*/ break;
        case Move::Type::Normal: {

            int thisPieceIdx = move.pieceType() + (whiteTurn ? 0 : 6);
            int pieceToTakeIdx = pieceAtSquare[move.to()];
            // if (move.pieceType() == 0) halfmoveClock = 0;

            bitboards[thisPieceIdx] ^= 1ULL << move.from();
            bitboards[thisPieceIdx] ^= 1ULL << move.to();
            pieceAtSquare[move.from()] = -1;
            pieceAtSquare[move.to()] = thisPieceIdx;

            if (pieceToTakeIdx != -1) { /*halfmoveClock = 0;*/ capturedPiece = pieceToTakeIdx; bitboards[pieceToTakeIdx] ^= 1ULL << move.to(); }
            updateCastlingRights(move, thisPieceIdx, pieceToTakeIdx, move.to());

            // en passant logic
            // bit shift instead of division
            if (move.pieceType() == 0 && abs(move.to()-move.from()) == 16) epSquare = (move.from() + move.to()) >> 1;
        }
    }

    whiteTurn = !whiteTurn;
    ply++;

    return capturedPiece;
}

void Board::castle(int afterCastleKingIdx, int beforeCastleRookIdx, int afterCastleRookIdx)
{
    int addIdx = whiteTurn ? 0 : 56;
    int bbIdx = whiteTurn ? 0 : 6;

    bitboards[bbIdx+5] ^= 1ULL << (beforeCastleKingIdx + addIdx);
    bitboards[bbIdx+5] ^= 1ULL << (afterCastleKingIdx + addIdx);
    pieceAtSquare[beforeCastleKingIdx + addIdx] = -1;
    pieceAtSquare[afterCastleKingIdx + addIdx] = bbIdx+5;

    bitboards[bbIdx+3] ^= 1ULL << (beforeCastleRookIdx + addIdx);
    bitboards[bbIdx+3] ^= 1ULL << (afterCastleRookIdx + addIdx);
    pieceAtSquare[beforeCastleRookIdx + addIdx] = -1;
    pieceAtSquare[afterCastleRookIdx + addIdx] = bbIdx+3;

    if (whiteTurn) { canCastleShortWhite_ = false; canCastleLongWhite_ = false; }
    else { canCastleShortBlack_ = false; canCastleLongBlack_ = false; }
}

void Board::enPassant(int sqFrom, int enPassantSquare)
{
    int ownPawnIdx = whiteTurn ? 0 : 6;
    int oppPawnIdx = 6-ownPawnIdx;
    int pawnTakenIdxOffset = whiteTurn ? -8 : 8;

    bitboards[ownPawnIdx] ^= 1ULL << sqFrom;
    bitboards[ownPawnIdx] ^= 1ULL << enPassantSquare;
    pieceAtSquare[sqFrom] = -1;
    pieceAtSquare[enPassantSquare] = ownPawnIdx;

    bitboards[oppPawnIdx] ^= 1ULL << (enPassantSquare + pawnTakenIdxOffset);
    pieceAtSquare[enPassantSquare + pawnTakenIdxOffset] = -1;
}

int Board::promote(int from, int to, int promoPiece)
{
    int ownPawnIdx = whiteTurn ? 0 : 6;
    int pieceToTakeIdx = pieceAt(to);

    bitboards[ownPawnIdx] ^= 1ULL << from;
    bitboards[ownPawnIdx+promoPiece] ^= 1ULL << to;
    pieceAtSquare[from] = -1;
    pieceAtSquare[to] = ownPawnIdx+promoPiece;

    if (pieceToTakeIdx != -1){
        bitboards[pieceToTakeIdx] ^= 1ULL << to;

        if (pieceToTakeIdx == 3){
            if (to == 0) canCastleLongWhite_ = false;
            else if (to == 7) canCastleShortWhite_ = false;
        }
        else if (pieceToTakeIdx == 9){
            if (to == 56) canCastleLongBlack_ = false;
            else if (to == 63) canCastleShortBlack_ = false;
        }
    }
    return pieceToTakeIdx;
}

void Board::unmakeMove(const Move& move, const Undo& undo)
{
    bareUnmakeMove(move, undo);
    prevPositions[currentZK]--;
    currentZK = generateZobristKey(*this); // implement Undo tracking later
}

void Board::bareUnmakeMove(const Move& move, const Undo& undo)
{

    ply--;
    whiteTurn = !whiteTurn;
    canCastleShortWhite_ = undo.canCastleShortWhite;
    canCastleLongWhite_ = undo.canCastleLongWhite;
    canCastleShortBlack_ = undo.canCastleShortBlack;
    canCastleLongBlack_ = undo.canCastleLongBlack;
    // halfmoveClock = undo.halfMoveClock;
    epSquare = undo.epSquare;

    switch (move.type()){
        case Move::Type::ShortCastle:
            uncastle(afterShortCastleKingIdx, beforeCastleKingIdx, afterShortCastleRookIdx, beforeShortCastleRookIdx); break;
        case Move::Type::LongCastle:
            uncastle(afterLongCastleKingIdx, beforeCastleKingIdx, afterLongCastleRookIdx, beforeLongCastleRookIdx); break;
        case Move::Type::EnPassant: unEnPassant(move.from(), epSquare); break;
        case Move::Type::Promotion: unpromote(move.from(), move.to(), move.promotionPiece(), undo.capturedPiece); break;
        case Move::Type::Normal:{
            int add = whiteTurn ? 0 : 6;
            int pieceType = move.pieceType()+add;

            bitboards[pieceType] ^= 1ULL << move.from();
            bitboards[pieceType] ^= 1ULL << move.to();
            pieceAtSquare[move.from()] = pieceType;
            pieceAtSquare[move.to()] = undo.capturedPiece;

            if (undo.capturedPiece != -1) bitboards[undo.capturedPiece] ^= 1ULL << move.to();
        }
    }

}

void Board::uncastle(int kingFrom, int kingTo, int rookFrom, int rookTo)
{
    int addIdx = whiteTurn ? 0 : 56;
    int bbIdx = whiteTurn ? 0 : 6;

    bitboards[bbIdx+5] ^= 1ULL << (kingFrom + addIdx);
    bitboards[bbIdx+5] ^= 1ULL << (kingTo + addIdx);
    pieceAtSquare[kingFrom + addIdx] = -1;
    pieceAtSquare[kingTo + addIdx] = bbIdx+5;

    bitboards[bbIdx+3] ^= 1ULL << (rookFrom + addIdx);
    bitboards[bbIdx+3] ^= 1ULL << (rookTo + addIdx);
    pieceAtSquare[rookFrom + addIdx] = -1;
    pieceAtSquare[rookTo + addIdx] = bbIdx+3;
}

void Board::unEnPassant(int from, int to)
{

    int add = whiteTurn ? 0 : 6;
    int offset = whiteTurn ? -8 : 8;

    bitboards[add] ^= 1ULL << to;
    bitboards[add] ^= 1ULL << from;
    pieceAtSquare[from] = add;
    pieceAtSquare[to] = -1;

    bitboards[6-add] ^= 1ULL << (to+offset);
    pieceAtSquare[to+offset] = 6-add;

}

void Board::unpromote(int from, int to, int promoPieceType, int capturedPiece)
{

    int add = whiteTurn ? 0 : 6;

    bitboards[promoPieceType+add] ^= 1ULL << to;
    pieceAtSquare[to] = capturedPiece;
    if (capturedPiece != -1) bitboards[capturedPiece] ^= 1ULL << to;

    bitboards[add] ^= 1ULL << from;
    pieceAtSquare[from] = add;

}

int Board::pieceAt(int sq) const
{
    return pieceAtSquare[sq];
}

void Board::updateCastlingRights(const Move& move, int pieceType, int capturedPieceIdx, int to)
{
    // King moved
    if (pieceType == 5){
        canCastleShortWhite_ = false;
        canCastleLongWhite_ = false;
    }
    else if (pieceType == 11){
        canCastleShortBlack_ = false;
        canCastleLongBlack_ = false;
    }

    // White rook moved
    else if (pieceType == 3){
        if (move.from() == beforeShortCastleRookIdx) canCastleShortWhite_ = false;
        else if (move.from() == beforeLongCastleRookIdx) canCastleLongWhite_ = false;
    }
    // Black rook moved
    else if (pieceType == 9){
        if (move.from() == beforeShortCastleRookIdx + kingOffset) canCastleShortBlack_ = false;
        else if (move.from() == beforeLongCastleRookIdx + kingOffset) canCastleLongBlack_ = false;
    }

    // White rook captured
    if (capturedPieceIdx == 3){
        if (to == 0) canCastleLongWhite_ = false;
        else if (to == 7) canCastleShortWhite_ = false;
    }

    // Black rook captured
    else if (capturedPieceIdx == 9){
        if (to == 56) canCastleLongBlack_ = false;
        else if (to == 63) canCastleShortBlack_ = false;
    }

}

const std::array<uint64_t, 12>& Board::getBitboards() const { return bitboards; }
bool Board::turn() const { return whiteTurn; }
int Board::enPassantSquare() const { return epSquare; }
uint64_t Board::allPieces() const
{
    return bitboards[0] | bitboards[1] | bitboards[2] | bitboards[3] |
           bitboards[4] | bitboards[5] | bitboards[6] | bitboards[7] |
           bitboards[8] | bitboards[9] | bitboards[10] | bitboards[11];
}
uint64_t Board::oppPieces() const
{
    int add = whiteTurn ? 6 : 0;
    return bitboards[add+0] | bitboards[add+1] | bitboards[add+2] |
           bitboards[add+3] | bitboards[add+4] | bitboards[add+5];
}
uint64_t Board::ownPieces() const
{
    int add = whiteTurn ? 0 : 6;
    return bitboards[add+0] | bitboards[add+1] | bitboards[add+2] |
           bitboards[add+3] | bitboards[add+4] | bitboards[add+5];
}
uint64_t Board::getColorPieces(bool color) const
{
    if (color == whiteTurn) return ownPieces();
    return oppPieces();
}
// not meant to be used in bot
int Board::countPieces() const
{
    int numPieces = 0;
    for (int i = 0; i < 12; i++) numPieces += __builtin_popcountll(bitboards[i]);
    return numPieces;
}
int Board::getPly() const { return ply; }
const std::array<int, 64>& Board::getPieceAtArray() const { return pieceAtSquare; }
uint64_t Board::getKey() const { return currentZK; }
bool Board::canCastleShortWhite() const { return canCastleShortWhite_; }
bool Board::canCastleLongWhite() const { return canCastleLongWhite_; }
bool Board::canCastleShortBlack() const { return canCastleShortBlack_; }
bool Board::canCastleLongBlack() const { return canCastleLongBlack_; }
int Board::getCastlingRights() const
{ return canCastleShortWhite_ + (canCastleLongWhite_ << 1) + (canCastleShortBlack_ << 2) + (canCastleLongBlack_ << 3); }