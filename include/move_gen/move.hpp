#pragma once

#include <cstdint>

class Move
{

    public:
        enum class Type : uint8_t {
            Normal,
            Promotion,
            ShortCastle,
            LongCastle,
            EnPassant
        };
    private:
        uint32_t data_;

    public:
        Move();
        Move(int from, int to, int pieceType, Type type = Type::Normal, int promo = 0);
        bool operator==(const Move& other) const;
        bool operator!=(const Move& other) const;
        static Move ShortCastle(bool turn);
        static Move LongCastle(bool turn);
        static Move EnPassant(int from, int to);
        int from() const;
        int to() const;
        int pieceType() const;
        Type type() const;
        int promotionPiece() const;
        bool isPromotion() const;
        bool isShortCastle() const;
        bool isLongCastle() const;
        bool isEnPassant() const;
        bool isCastle() const;
        bool isNullMove() const;

};