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
        Move(int from, int to, int pieceType, Type type = Type::Normal, int promo = 0);
        static Move ShortCastle();
        static Move LongCastle();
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

};