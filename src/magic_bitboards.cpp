#include <cstdint>
#include <algorithm>
#include <array>
#include <vector>

static constexpr std::array<uint64_t, 64> rookMagicNumbers =
{
	0x1100108000c10120ULL,	0x81002100c0008010ULL,	0x2100200040283100ULL,	0x1080100084800800ULL,
	0x80240080080042ULL,	0x100080100220400ULL,	0x4500049421000200ULL,	0x88001000040a080ULL,
	0x800800040009060ULL,	0x2010401008402000ULL,	0x800801000882000ULL,	0xa0040100a0060ULL,
	0x824200201c083200ULL,	0x20220010a8040200ULL,	0x48220008c1040200ULL,	0x9008000c0800500ULL,
	0x840808000204001ULL,	0x409404000201000ULL,	0x101001040a001ULL,	    0x11010050004820ULL,
	0x808008000401ULL,	    0x4004008002000480ULL,	0x60020c0016081015ULL,	0x20004024883ULL,
	0x8011c00080008320ULL,	0x44a008200610143ULL,	0x100a00100110042ULL,	0x10001300204900ULL,
	0x4000280280040080ULL,	0x106010200240810ULL,	0x2480100400084132ULL,	0x82a000820000c421ULL,
	0x4400400080801020ULL,	0x1010012004c00248ULL,	0x82005042002280ULL,	0x2010008110800800ULL,
	0x1408080101001014ULL,	0x89200050a003008ULL,	0xa0010804005210ULL,	0x200101420000a4ULL,
	0x204004808004ULL,	    0x22000c030004009ULL,	0x104500c220050011ULL,	0x50010800808010ULL,
	0x4601001108010004ULL,	0x8d000400130008ULL,	0x8001082502540010ULL,	0x4001000480c10006ULL,
	0x1680408000210900ULL,	0x400920028080ULL,	    0x254200170008180ULL,	0x8639001000900ULL,
	0x28c008004080080ULL,	0x204000480820080ULL,	0x14000821d0020400ULL,	0x80406400810200ULL,
	0x8010a10290800041ULL,	0x20108100284001ULL,	0x8010400820001501ULL,	0x5000100008210045ULL,
	0x22002824a09012ULL,	0x40200018c083012ULL,	0x8042081000c10204ULL,	0x108050400a14982ULL
};
static constexpr std::array<uint64_t, 64> bishopMagicNumbers =
{
	0x4c08200082810702ULL,	0x4010910204204200ULL,	0x81c2c0882010012ULL,	0x2080e0242000110ULL,
	0x3104040201000ULL,  	0x84322210c0444105ULL,	0x4420e20205010ULL,	    0x401040114010402ULL,
	0xc4730101020d080ULL,	0x4831049022404100ULL,	0x80800c08000ULL,	    0x5104910408840000ULL,
	0x480310408010c1ULL,	0x4800084406200000ULL,	0xc0050108024000ULL,	0x812201042002ULL,
	0x16020102009a301ULL,	0x4840450241840c3ULL,	0x1044000220240100ULL,	0x204001a41020000ULL,
	0xc8100a090401800ULL,	0x8401400200422000ULL,	0x1000208020730ULL,	    0x808202052300ULL,
	0x2050100409021082ULL,	0x50048002144400ULL,	0x2200405014010200ULL,	0x84040208021004ULL,
	0x200840200802002ULL,	0x808022002008408ULL,	0x48004249091800ULL,	0x20820083010080ULL,
	0xc1002c963604802ULL,	0x8004046000020240ULL,	0x8000280100080200ULL,	0xa0000a0080080281ULL,
	0x19816100401400c0ULL,	0x20084300a78080ULL,	0x812248a00010804ULL,	0x8048220009a00ULL,
	0x2802010440202002ULL,	0x404008250002900ULL,	0x204a108c0400800ULL,	0x60800c208010084ULL,
	0x4080821040400400ULL,	0x2002201401020420ULL,	0x44086801000040ULL,	0x80100200c0400100ULL,
	0x2082208050010ULL,	    0x2062210128208000ULL,	0x41002009e210001ULL,	0x443a083484040002ULL,
	0x405012082440822ULL,	0x401414234010a22ULL,	0x4200421420004ULL,	    0x4008021422420888ULL,
	0xa11c404c04202600ULL,	0xc0013a1a8041014ULL,	0x16400000a2091040ULL,	0x2008000002c20200ULL,
	0x2000800050202200ULL,	0x60000010a0110110ULL,	0x2501204080800c0ULL,	0x3489080905440100ULL
};

static std::array<uint64_t, 64> rookOccupancyMasks;
static std::array<uint64_t, 64> bishopOccupancyMasks;
static std::array<int, 64> numRelevantBitsRook;
static std::array<int, 64> numRelevantBitsBishop;
static std::array<std::array<uint64_t, 1ULL << 12>, 64> rookMoveTable;
static std::array<std::array<uint64_t, 1ULL << 12>, 64> bishopMoveTable;

// Given square (0..63), generate rook occupancy mask
static uint64_t generateRookOccupancyMask(int square)
{
    uint64_t mask = 0ULL;

    int rank = square / 8;
    int file = square % 8;

    // Horizontal (rank) - squares between file 1 and 6, excluding edges
    for (int f = file + 1; f < 7; f++)  // right side, exclude edge file 7
        mask |= 1ULL << (rank * 8 + f);
    for (int f = file - 1; f > 0; f--)  // left side, exclude edge file 0
        mask |= 1ULL << (rank * 8 + f);

    // Vertical (file) - squares between rank 1 and 6, excluding edges
    for (int r = rank + 1; r < 7; r++) // up, exclude edge rank 7
        mask |= 1ULL << (r * 8 + file);
    for (int r = rank - 1; r > 0; r--) // down, exclude edge rank 0
        mask |= 1ULL << (r * 8 + file);

    return mask;
}

// Generate rook attacks given blocker manually
static uint64_t computeRookAttacks(int sq, uint64_t blockers)
{

    uint64_t attacks = 0ULL;
    int rank = sq / 8;
    int file = sq % 8;

    // Move upwards (rank increasing)
    for (int r = rank + 1; r < 8; r++) {
        int sqTo = r * 8 + file;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Move downwards (rank decreasing)
    for (int r = rank - 1; r >= 0; r--) {
        int sqTo = r * 8 + file;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Move right (file increasing)
    for (int f = file + 1; f < 8; f++) {
        int sqTo = rank * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Move left (file decreasing)
    for (int f = file - 1; f >= 0; f--) {
        int sqTo = rank * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    return attacks;
}

// Given square (0..63), generate bishop occupancy mask
static uint64_t generateBishopOccupancyMask(int sq)
{

    uint64_t mask = 0ULL;
    int rank = sq / 8;
    int file = sq % 8;

    // Up-right
    for (int r = rank + 1, f = file + 1; r < 7 && f < 7; r++, f++)
        mask |= 1ULL << (r * 8 + f);

    // Up-left
    for (int r = rank + 1, f = file - 1; r < 7 && f > 0; r++, f--)
        mask |= 1ULL << (r * 8 + f);

    // Down-right
    for (int r = rank - 1, f = file + 1; r > 0 && f < 7; r--, f++)
        mask |= 1ULL << (r * 8 + f);

    // Down-left
    for (int r = rank - 1, f = file - 1; r > 0 && f > 0; r--, f--)
        mask |= 1ULL << (r * 8 + f);

    return mask;

}

// Generate bishop attacks given blocker manually
static uint64_t computeBishopAttacks(int sq, uint64_t blockers)
{

    uint64_t attacks = 0ULL;
    int rank = sq / 8;
    int file = sq % 8;

    // Directions: up-right, up-left, down-right, down-left
    // We'll move step-by-step until we hit edge or blocker
    // Up-right: rank+1, file+1
    for (int r = rank + 1, f = file + 1; r < 8 && f < 8; r++, f++) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break; // stop if blocked
    }

    // Up-left: rank+1, file-1
    for (int r = rank + 1, f = file - 1; r < 8 && f >= 0; r++, f--) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Down-right: rank-1, file+1
    for (int r = rank - 1, f = file + 1; r >= 0 && f < 8; r--, f++) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Down-left: rank-1, file-1
    for (int r = rank - 1, f = file - 1; r >= 0 && f >= 0; r--, f--) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    return attacks;

}

static std::array<uint64_t, 64> generateOccupancyMasks(bool isRook)
{
    std::array<uint64_t, 64> occupancyMasks;
    for (int sq = 0; sq < 64; sq++){
        occupancyMasks[sq] = isRook ? generateRookOccupancyMask(sq) : generateBishopOccupancyMask(sq);
    }
    return occupancyMasks;
}

static int countBits(uint64_t num)
{
    int count = 0;
    for (int i = 0; i < 64; i++) if (num & (1ULL << i)) count++;
    return count;
}

static std::array<int, 64> getNumRelevantBits(bool isRook)
{
    std::array<int, 64> relevantBits;
    for (int i = 0; i < 64; i++)
        relevantBits[i] = countBits(isRook ? rookOccupancyMasks[i] : bishopOccupancyMasks[i]);
    return relevantBits;
}

static std::vector<int> getBitsFromMask(uint64_t mask)
{
    std::vector<int> bits;
    for (int i = 0; i < 64; i++) if (mask & (1ULL << i)) bits.push_back(i);
    return bits;
}

// For a given occupancy mask, generate all blocker boards (subsets)
static std::vector<uint64_t> generateBlockerSubsets(uint64_t occupancyMask)
{
    std::vector<uint64_t> subsets;
    auto bits = getBitsFromMask(occupancyMask);
    int n = bits.size();

    int subsetCount = 1 << n;
    subsets.reserve(subsetCount);

    for (int subsetIndex = 0; subsetIndex < subsetCount; subsetIndex++){
        uint64_t subset = 0ULL;
        for (int bitIndex = 0; bitIndex < n; bitIndex++)
            if (subsetIndex & (1 << bitIndex)) subset |= 1ULL << bits[bitIndex];
        subsets.push_back(subset);
    }

    return subsets;
}

static std::array<uint64_t, 1ULL << 12> generateMoveMapAtSquare(int square, bool isRook)
{

    uint64_t magic = isRook ? rookMagicNumbers[square] : bishopMagicNumbers[square];
    uint64_t occupancyMask = isRook ? rookOccupancyMasks[square] : bishopOccupancyMasks[square];
    std::vector<uint64_t> blockers = generateBlockerSubsets(occupancyMask);
    int n = blockers.size();
    std::vector<uint64_t> attacks;
    attacks.reserve(n);
    for (uint64_t blocker : blockers) 
        attacks.push_back(isRook ? computeRookAttacks(square, blocker) : computeBishopAttacks(square, blocker));
    int relevantBits = countBits(occupancyMask);

    std::array<uint64_t, 1ULL << 12> map;
    for (int i = 0; i < n; i++) {
        uint64_t index = (blockers[i] * magic) >> (64 - relevantBits);
        map[index] = attacks[i];
    }
    return map;

}

static std::array<std::array<uint64_t, 1ULL << 12>, 64> generateMoveMap(bool isRook)
{
    std::array<std::array<uint64_t, 1ULL << 12>, 64> moves;
    for (int sq = 0; sq < 64; sq++) moves[sq] = (generateMoveMapAtSquare(sq, isRook));
    return moves;
}

void initMagicBitboards()
{
    rookOccupancyMasks = generateOccupancyMasks(true);
    bishopOccupancyMasks = generateOccupancyMasks(false);
    numRelevantBitsRook = getNumRelevantBits(true);
    numRelevantBitsBishop = getNumRelevantBits(false);
    rookMoveTable = generateMoveMap(true);
    bishopMoveTable = generateMoveMap(false);
}

uint64_t bishopMoves(int sq, uint64_t allPieces, uint64_t ownPieces)
{
    uint64_t blockers = bishopOccupancyMasks[sq] & allPieces;
    return bishopMoveTable[sq][(blockers * bishopMagicNumbers[sq]) >> (64 - numRelevantBitsBishop[sq])] & ~ownPieces;
}

uint64_t rookMoves(int sq, uint64_t allPieces, uint64_t ownPieces)
{
    uint64_t blockers = rookOccupancyMasks[sq] & allPieces;
    return rookMoveTable[sq][(blockers * rookMagicNumbers[sq]) >> (64 - numRelevantBitsRook[sq])] & ~ownPieces;
}

uint64_t bishopMoves(int sq, uint64_t allPieces)
{
    uint64_t blockers = bishopOccupancyMasks[sq] & allPieces;
    return bishopMoveTable[sq][(blockers * bishopMagicNumbers[sq]) >> (64 - numRelevantBitsBishop[sq])];
}

uint64_t rookMoves(int sq, uint64_t allPieces)
{
    uint64_t blockers = rookOccupancyMasks[sq] & allPieces;
    return rookMoveTable[sq][(blockers * rookMagicNumbers[sq]) >> (64 - numRelevantBitsRook[sq])];
}