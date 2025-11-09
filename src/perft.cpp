#include <iostream>
#include <cstdint>
#include <chrono>
#include "board.hpp"

struct PerftResults {
    std::uint64_t all_nodes = 0;
    std::uint64_t captures = 0;
    std::uint64_t enpassants = 0;
    std::uint64_t castles = 0;
    std::uint64_t promotions = 0;
    template<typename T>
    void add(const T& move){
        all_nodes++;
        if constexpr (std::is_same_v<T, CaptureMove>){
            captures++;
        } else if constexpr (std::is_same_v<T, CastleMove>){
            castles++;
        } else if constexpr (std::is_same_v<T, EnpassantMove>){
            enpassants++;
            captures++;
        } else if constexpr (std::is_same_v<T, PromotionMove>){
            promotions++;
        } else if constexpr (std::is_same_v<T, PromotionCaptureMove>){
            promotions++;
            captures++;
        }
    }
    void print(){
        std::cout << "All nodes: " << all_nodes << std::endl;
        std::cout << "Captures: " << captures << std::endl;
        std::cout << "En passants: " << enpassants << std::endl;
        std::cout << "Castles: " << castles << std::endl;
        std::cout << "Promotions: " << promotions << std::endl;
    }
};
std::uint64_t Perft(Board &board, int depth, PerftResults& results){
    
    if (depth == 0){
        return 1ull;
    }
    results.all_nodes++;

    std::uint64_t leaf_nodes = 0;
    MoveList move_list;
    board.gen_moves(move_list);
    
    /*ITERATE_MOVE_LIST(move_list, move, {
        if (board.make_move(move)){
            if (depth == 1){
                results.add(move);
            }
            leaf_nodes += Perft(board, depth - 1, results);
        }
        board.unmake_move(move);
    });*/
    return leaf_nodes;
}

int main(){
    auto start = std::chrono::high_resolution_clock::now();
    Board board = Board::from_fen("r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", ZobristNumbers::random());
    int depth = 5;
    PerftResults results;
    std::uint64_t nodes = Perft(board, depth, results);
    std::cout << "Leaf nodes:\t" << nodes << std::endl;
    results.print();
    auto stop = std::chrono::high_resolution_clock::now();
    std::chrono::duration<float> duration = stop - start;
    std::cout << "Time: " << duration.count() << "s" << std::endl;
    std::cout << "Nodes per second: " << results.all_nodes / duration.count() << std::endl;
}