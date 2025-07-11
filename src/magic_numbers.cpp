// #include <cstdint>
// #include <algorithm>
// #include <array>
// #include <vector>
// #include <unordered_map>
// #include <random>
// #include <iostream>

// // Given square (0..63), generate rook occupancy mask
// static uint64_t generateRookOccupancyMask(int square)
// {
//     uint64_t mask = 0ULL;

//     int rank = square / 8;
//     int file = square % 8;

//     // Horizontal (rank) - squares between file 1 and 6, excluding edges
//     for (int f = file + 1; f < 7; f++)  // right side, exclude edge file 7
//         mask |= 1ULL << (rank * 8 + f);
//     for (int f = file - 1; f > 0; f--)  // left side, exclude edge file 0
//         mask |= 1ULL << (rank * 8 + f);

//     // Vertical (file) - squares between rank 1 and 6, excluding edges
//     for (int r = rank + 1; r < 7; r++) // up, exclude edge rank 7
//         mask |= 1ULL << (r * 8 + file);
//     for (int r = rank - 1; r > 0; r--) // down, exclude edge rank 0
//         mask |= 1ULL << (r * 8 + file);

//     return mask;
// }

// // Given square (0..63), generate bishop occupancy mask
// static uint64_t generateBishopOccupancyMask(int sq)
// {

//     uint64_t mask = 0ULL;
//     int rank = sq / 8;
//     int file = sq % 8;

//     // Up-right
//     for (int r = rank + 1, f = file + 1; r < 7 && f < 7; r++, f++)
//         mask |= 1ULL << (r * 8 + f);

//     // Up-left
//     for (int r = rank + 1, f = file - 1; r < 7 && f > 0; r++, f--)
//         mask |= 1ULL << (r * 8 + f);

//     // Down-right
//     for (int r = rank - 1, f = file + 1; r > 0 && f < 7; r--, f++)
//         mask |= 1ULL << (r * 8 + f);

//     // Down-left
//     for (int r = rank - 1, f = file - 1; r > 0 && f > 0; r--, f--)
//         mask |= 1ULL << (r * 8 + f);

//     return mask;

// }

// static std::array<uint64_t, 64> generateOccupancyMasks(bool isRook)
// {
//     std::array<uint64_t, 64> occupancyMasks;
//     for (int sq = 0; sq < 64; sq++){
//         occupancyMasks[sq] = isRook ? generateRookOccupancyMask(sq) : generateBishopOccupancyMask(sq);
//     }
//     return occupancyMasks;
// }

// static std::array<uint64_t, 64> rookOccupancyMasks = generateOccupancyMasks(true);
// static std::array<uint64_t, 64> bishopOccupancyMasks = generateOccupancyMasks(false);

// static std::vector<int> getBitsFromMask(uint64_t mask)
// {
//     std::vector<int> bits;
//     for (int i = 0; i < 64; i++) if (mask & (1ULL << i)) bits.push_back(i);
//     return bits;
// }

// // For a given occupancy mask, generate all blocker boards (subsets)
// static std::vector<uint64_t> generateBlockerSubsets(uint64_t occupancyMask)
// {
//     std::vector<uint64_t> subsets;
//     auto bits = getBitsFromMask(occupancyMask);
//     int n = bits.size();

//     int subsetCount = 1 << n;
//     subsets.reserve(subsetCount);

//     for (int subsetIndex = 0; subsetIndex < subsetCount; subsetIndex++){
//         uint64_t subset = 0ULL;
//         for (int bitIndex = 0; bitIndex < n; bitIndex++)
//             if (subsetIndex & (1 << bitIndex)) subset |= 1ULL << bits[bitIndex];
//         subsets.push_back(subset);
//     }

//     return subsets;
// }

// static int countBits(uint64_t num)
// {
//     int count = 0;
//     for (int i = 0; i < 64; i++) if (num & (1ULL << i)) count++;
//     return count;
// }

// static uint64_t random_uint64()
// {
//     static std::mt19937_64 gen(std::random_device{}());
//     static std::uniform_int_distribution<uint64_t> dis;
//     return dis(gen);
// }

// static bool checkMagicNumber
// (int square, uint64_t occupancyMask, std::vector<uint64_t> blockers, uint64_t magic)
// {

//     int n = blockers.size();
//     int relevantBits = countBits(occupancyMask);
//     std::unordered_map<uint64_t, uint64_t> map;
//     for (int i = 0; i < n; i++) {
//         uint64_t index = (blockers[i] * magic) >> (64 - relevantBits);
//         if (map.count(index) != 0) return false;
//         else map[index] = 1;
//     }
//     return true;

// }

// static void generateMagicNumbers(bool isRook)
// {
//     for (int square = 0; square < 64; square++){
//         uint64_t occupancyMask = isRook ? rookOccupancyMasks[square] : bishopOccupancyMasks[square];
//         std::vector<uint64_t> blockers = generateBlockerSubsets(occupancyMask);

//         bool found = false;
//         while (!found){
//             uint64_t magic = random_uint64() & random_uint64() & random_uint64();
//             found = checkMagicNumber(square, occupancyMask, blockers, magic);
//             if (found) std::cout << "\t0x" << std::hex << magic << "ULL,\n" << std::dec;
//         }
//     }
// }

// int main()
// {
//     // Start timer
//     auto start = std::chrono::high_resolution_clock::now();

//     std::cout << "ROOK NUMBERS: \n";
//     generateMagicNumbers(true);
//     std::cout << "BISHOP NUMBERS: \n";
//     generateMagicNumbers(false);

//     // Stop timer
//     auto end = std::chrono::high_resolution_clock::now();

//     // Calculate duration in seconds
//     std::chrono::duration<double> elapsed = end - start;
//     std::cout << "Magic Number Generated In: " << elapsed.count() << " seconds\n";
// }