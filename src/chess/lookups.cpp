#include "lookups.hpp"
#include "bitboard.hpp"
#include <random>
#include <cassert>

std::uint64_t square_move_mask(int square, int file_offset, int rank_offset){
    int old_file = file_from_square(square);
    int old_rank = rank_from_square(square); 
    int new_file = old_file + file_offset;
    int new_rank = old_rank + rank_offset;
    if (new_file < 0 || new_file > 7 || new_rank < 0 || new_rank > 7){
        return 0;
    }
    int new_square = square + file_offset + rank_offset * 8;
    return 1ull << new_square;
}

std::array<std::uint64_t, 64> generate_knight_lut(){
    std::array<std::uint64_t, 64> lut;
    for (int square = 0; square < 64; square++){
        std::uint64_t mask = 0;
        mask |= square_move_mask(square, -2, -1);
        mask |= square_move_mask(square, -2, 1);
        mask |= square_move_mask(square, 2, -1);
        mask |= square_move_mask(square, 2, 1);
        mask |= square_move_mask(square, -1, -2);
        mask |= square_move_mask(square, -1, 2);
        mask |= square_move_mask(square, 1, -2);
        mask |= square_move_mask(square, 1, 2);
        lut[square] = mask;
    }
    return lut;
}
std::array<std::uint64_t, 64> generate_king_lut(){
    std::array<std::uint64_t, 64> lut;
    for (int square = 0; square < 64; square++){
        std::uint64_t mask = 0;
        mask |= square_move_mask(square, -1, 0);
        mask |= square_move_mask(square, -1, 1);
        mask |= square_move_mask(square, -1, -1);
        mask |= square_move_mask(square, 1, 0);
        mask |= square_move_mask(square, 1, -1);
        mask |= square_move_mask(square, 1, 1);
        mask |= square_move_mask(square, 0, -1);
        mask |= square_move_mask(square, 0, 1);
        lut[square] = mask;
    }
    return lut;
}


std::array<std::uint64_t, 64> generate_rook_masks(){
    std::array<std::uint64_t, 64> masks;
    for (int square = 0; square < 64; square++){
        std::uint64_t mask = 0;
        for (int i = square + 1, file = file_from_square(square) + 1; file <= 6; i++, file++){
            mask |= (1ull << i);
        }
        for (int i = square - 1, file = file_from_square(square) - 1; file >= 1; i--, file--){
            mask |= (1ull << i);
        }
        for (int i = square + 8, rank = rank_from_square(square) + 1; rank <= 6; i+=8, rank++){
            mask |= (1ull << i);
        }
        for (int i = square - 8, rank = rank_from_square(square) - 1; rank >= 1; i-=8, rank--){
            mask |= (1ull << i);
        }
        masks[square] = mask;
    }
    return masks;
}
std::array<std::uint64_t, 64> generate_bishop_masks(){
    std::array<std::uint64_t, 64> masks;
    for (int square = 0; square < 64; square++){
        std::uint64_t mask = 0;
        for (int i = square + 9, file = file_from_square(square) + 1, rank = rank_from_square(square) + 1;
            file <= 6 && rank <= 6; i+=9, file++, rank++){
            mask |= (1ull << i);
        }
        for (int i = square + 7, file = file_from_square(square) - 1, rank = rank_from_square(square) + 1;
            file >= 1 && rank <= 6; i+=7, file--, rank++){
            mask |= (1ull << i);
        }
        for (int i = square - 9, file = file_from_square(square) - 1, rank = rank_from_square(square) - 1;
            file >= 1 && rank >= 1; i-=9, file--, rank--){
            mask |= (1ull << i);
        }
        for (int i = square - 7, file = file_from_square(square) + 1, rank = rank_from_square(square) - 1;
            file <= 6 && rank >= 1; i-=7, file++, rank--){
            mask |= (1ull << i);
        }
        masks[square] = mask;
    }
    return masks;
}
std::array<std::uint64_t, 64> generate_wpawn_move_masks(){
    std::array<std::uint64_t, 64> masks;
    for (int i = 0; i < 64; i++){
        int rank = rank_from_square(i);
        std::uint64_t mask = 0;
        mask |= square_move_mask(i, 0, 1);
        if (rank == 1){
            mask |= square_move_mask(i, 0, 2);
        }
        masks[i] = mask;
    }
    return masks;
}
std::array<std::uint64_t, 64> generate_wpawn_cap_masks(){
    std::array<std::uint64_t, 64> masks;
    for (int i = 0; i < 64; i++){
        std::uint64_t mask = 0;
        mask |= square_move_mask(i, -1, 1);
        mask |= square_move_mask(i, 1, 1);
        masks[i] = mask;
    }
    return masks;
}
std::array<std::uint64_t, 64> generate_bpawn_move_masks(){
    std::array<std::uint64_t, 64> masks;
    for (int i = 0; i < 64; i++){
        int rank = rank_from_square(i);
        std::uint64_t mask = 0;
        mask |= square_move_mask(i, 0, -1);
        if (rank == 6){
            mask |= square_move_mask(i, 0, -2);
        }
        masks[i] = mask;
    }
    return masks;
}
std::array<std::uint64_t, 64> generate_bpawn_cap_masks(){
    std::array<std::uint64_t, 64> masks;
    for (int i = 0; i < 64; i++){
        std::uint64_t mask = 0;
        mask |= square_move_mask(i, -1, -1);
        mask |= square_move_mask(i, 1, -1);
        masks[i] = mask;
    }
    return masks;
}
const std::array<std::uint64_t, 64> rook_masks = generate_rook_masks();
const std::array<std::uint64_t, 64> bishop_masks = generate_bishop_masks();
const std::array<std::uint64_t, 64> wpawn_move_masks = generate_wpawn_move_masks();
const std::array<std::uint64_t, 64> wpawn_cap_masks = generate_wpawn_cap_masks();
const std::array<std::uint64_t, 64> bpawn_move_masks = generate_bpawn_move_masks();
const std::array<std::uint64_t, 64> bpawn_cap_masks = generate_bpawn_cap_masks();

int magic_hash(std::uint64_t mask, std::uint64_t magic, int bits){
    return (int)((mask * magic) >> (64 - bits));
}


std::vector<std::uint64_t> generate_bitboard_permutations(std::uint64_t mask){
    int num_ones = bitboard_count_ones(mask);
    int num_permutations = 1ull << num_ones;
    std::vector<std::uint64_t> permutations(num_permutations);
    
    for (int i = 0; i < num_permutations; i++){
        std::uint64_t new_mask = 0;
        
        int j = 1;
        ITERATE_BITBOARD(mask, ls1b){
            if (i & j){
                new_mask |= ls1b;
            }
            j *= 2;
        }

        permutations[i] = new_mask;
    }
    return permutations;
}

std::uint64_t MagicTable::get(std::uint64_t composite) const {
    return table[magic_hash(composite, magic, bits)];    
}
std::uint64_t generate_random_magic(){
    static std::random_device rd;
    static std::mt19937 mt(rd());
    static std::uniform_int_distribution<unsigned long long> dis(0, std::numeric_limits<unsigned long long>::max());
    return dis(mt) & dis(mt) & dis(mt);
}

MagicTable generate_magic_table(int square, bool is_rook){
    static const int rook_bits[64] = {
        12, 11, 11, 11, 11, 11, 11, 12,
        11, 10, 10, 10, 10, 10, 10, 11,
        11, 10, 10, 10, 10, 10, 10, 11,
        11, 10, 10, 10, 10, 10, 10, 11,
        11, 10, 10, 10, 10, 10, 10, 11,
        11, 10, 10, 10, 10, 10, 10, 11,
        11, 10, 10, 10, 10, 10, 10, 11,
        12, 11, 11, 11, 11, 11, 11, 12
    };
    static const int bishop_bits[64] = {
        6, 5, 5, 5, 5, 5, 5, 6,
        5, 5, 5, 5, 5, 5, 5, 5,
        5, 5, 7, 7, 7, 7, 5, 5,
        5, 5, 7, 9, 9, 7, 5, 5,
        5, 5, 7, 9, 9, 7, 5, 5,
        5, 5, 7, 7, 7, 7, 5, 5,
        5, 5, 5, 5, 5, 5, 5, 5,
        6, 5, 5, 5, 5, 5, 5, 6
    };
    
    std::uint64_t mask = is_rook ? rook_masks[square] : bishop_masks[square];
    std::vector<std::uint64_t> permutations = generate_bitboard_permutations(mask);
    std::vector<std::uint64_t> move_masks(permutations.size());
    for (int i = 0; i < permutations.size(); i++){
        std::uint64_t move_mask = 0;

        std::array<int, 4> horizontal_directions = is_rook ? std::array{1, 0, -1, 0} : std::array{1, -1, -1, 1};
        std::array<int, 4> vertical_directions = is_rook ? std::array{0, 1, 0, -1} : std::array{1, 1, -1, -1};
        for (int dir = 0; dir < 4; dir++){
            int file_offset = 0;
            int rank_offset = 0;
            while(true) {
                file_offset += horizontal_directions[dir];
                rank_offset += vertical_directions[dir];
                std::uint64_t square_mask = square_move_mask(square, file_offset, rank_offset);
                if (square_mask == 0){
                    break;
                }
                move_mask |= square_mask;
                if (square_mask & permutations[i]) {
                    break;
                }
            }
        }
        move_masks[i] = move_mask;
    }
    
    int bits = is_rook ? rook_bits[square] : bishop_bits[square];
    std::vector<std::uint64_t> table(1 << bits);
    std::uint64_t magic;
    
    bool found = false;
    const int attempts = 1e8;
    for (int attempt = 0; attempt < attempts; attempt++){
        found = true;
        std::fill(table.begin(), table.end(), 0ull);
        magic = generate_random_magic();
        for (int i = 0; i < permutations.size(); i++){
            std::uint64_t permutation = permutations[i];
            std::uint64_t move_mask = move_masks[i];
            int hash = magic_hash(permutation, magic, bits);
            if (table[hash] == 0ull){
                table[hash] = move_mask;
            } else if (table[hash] != move_mask){
                found = false;
                break;
            }
        }
        if (found){
            break;
        }
    }
    return MagicTable(table, magic, bits);
}

std::array<MagicTable, 64> generate_bishop_lut(){
    std::array<MagicTable, 64> tables;
    for (int i = 0; i < tables.size(); i++){
        tables[i] = generate_magic_table(i, false);
    }
    return tables;
}
std::array<MagicTable, 64> generate_rook_lut(){
    std::array<MagicTable, 64> tables;
    for (int i = 0; i < tables.size(); i++){
        tables[i] = generate_magic_table(i, true);
    }
    return tables;
}
const std::array<std::uint64_t, 64> king_lut = generate_king_lut();
const std::array<std::uint64_t, 64> knight_lut = generate_knight_lut();
const std::array<MagicTable, 64> rook_lut = generate_rook_lut();
const std::array<MagicTable, 64> bishop_lut = generate_bishop_lut();
