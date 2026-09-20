#include "chess/bitboard.hpp"
#include "chess/board.hpp"
#include "chess/pieces.hpp"
#include "chess/search.hpp"
#include "utils.hpp"
#include <atomic>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <mutex>
#include <optional>
#include <sstream>
#include <chrono>
#include <thread>
#include <type_traits>
#include <variant>

void ids_time_test(int max_depth, int moves, std::ofstream &file){
    Board board = board_startpos(ZobristNumbers::random());
    TranspositionTable wtable;
    TranspositionTable btable;
    std::stringstream pgn;
    if (moves == 0){
        moves = 10000;
    }
    for (int i = 0; i < moves * 2; i++){
        PVTable old_pv(0);
        SearchResult res;
        std::chrono::high_resolution_clock::time_point begin = std::chrono::high_resolution_clock::now();
        std::array<int, 100> node_counts{};
        for (int depth = 1; depth <= max_depth; depth++){
            PVTable new_pv(depth);
            //TranspositionTable& tt = board.get_current_player() == Player::white ? wtable : btable;
            //res = search(board, table, old_pv, new_pv, depth, node_counts[depth - 1]);
            //std::cout << "now: " << node_counts[depth - 1] << std::endl;
            old_pv = new_pv;
        }
        bool game_over = false; 
        std::visit([&](auto&& move){
            if constexpr (std::is_same_v<typeof(move), std::monostate>) {
                game_over = true;
            }
        }, res.move);
        if (game_over){
            break;
        }
        
        float abf = 0;
        for (int i = 0; i < max_depth - 1; i++){
            abf += (node_counts[i + 1] / static_cast<float>(node_counts[i])) / (max_depth - 1);
        }
        std::cout << "Actual average factor: " << abf << std::endl;
        file << "Actual average factor: " << abf << std::endl;
        
        std::cout << "Average branching factor: " << pow(node_counts[max_depth - 1], 1.0f/max_depth) << std::endl;
        file << "Average branching factor: " << pow(node_counts[max_depth - 1], 1.0f/max_depth) << std::endl;
        if (board.get_current_player() == Player::black){
            res.eval = -res.eval;
        }
        std::chrono::high_resolution_clock::time_point end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float> duration = end - begin;
        std::stringstream ss;
        ss << (i + 2) / 2 << ". Move: " << move_lan(res.move, true) << " " << move_san(res.move, board) << 
        " Eval: " << res.eval << " Time: " <<
        duration.count() << "s" << std::endl;
        std::cout << ss.str();
        std::cout << board_to_fen(board) << std::endl;
        file << board_to_fen(board) << std::endl;
        file << ss.str();
        if (i % 2 == 0){
            pgn << (i + 2) / 2 << ". ";
        }
        pgn << move_san(res.move, board) << " ";
        std::visit([&](auto&& move){
            if constexpr (!std::is_same_v<typeof(move), std::monostate>) {
                board.make_move(move);
            }
        }, res.move);
    }
    file << pgn.str() << std::endl;
    std::cout << "Testing done!" << std::endl;

    //std::cout << "bestmove " << moveany_str(res.move) << " " << res.eval << std::endl;
}
struct IDSResult {
    SearchResult res;
    int reached_depth;
    std::chrono::duration<double> time;
    int node_count;
};
// Set max_depth or time to 0 for unlimited.
IDSResult ids(
    Board board, TranspositionTable& tt, int num_of_threads,
    std::optional<int> max_depth = std::nullopt,
    std::optional<std::chrono::duration<double>> time = std::nullopt
){
    std::chrono::high_resolution_clock::time_point begin = std::chrono::high_resolution_clock::now();

    std::mutex res_mutex;
    SearchResult search_res;
    PVTable pv_res(0);
    int node_count_res = 0; 
    int node_count_last = 0;
    int reached_depth = 0;

    std::atomic<bool> stop = false;

    if (!max_depth){
        max_depth = std::numeric_limits<int>::max();
    }
    std::thread timer_thread;
    if (time){
        timer_thread = std::thread([&begin, &time, &stop](){
            while (true){
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
                std::chrono::high_resolution_clock::time_point now = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> elapsed = now - begin;
                if (elapsed > time || stop.load(std::memory_order_relaxed)){
                    stop.store(true, std::memory_order_relaxed);
                    break;
                }
            }
        });
    }
    for (int depth = 1; depth <= max_depth; depth++){
        int node_count_at_depth = 0;
        ParallelSearchTable pst;
        auto single_search = 
        [&board, &tt, &pst, &pv_res, &depth, &res_mutex, &search_res, &node_count_at_depth, &reached_depth, &stop](){
            Board board_cpy = board;
            PVTable pv_res_cpy = pv_res;
            PVTable new_pv(depth);
            int node_count = 0;
            SearchResult res = search(
                board_cpy, evaluate, tt, pst,
                pv_res_cpy, new_pv, depth, node_count, stop);
            if (board.get_current_player() == Player::black){
                res.eval *= -1;
            }
            if (!stop.load()){
                std::lock_guard<std::mutex> lg(res_mutex);
                node_count_at_depth += node_count;
                reached_depth = depth;
                search_res = res;
                pv_res = new_pv;
            }
        };
        std::vector<std::thread> threads;
        for (int i = 0; i < num_of_threads; i++){
            threads.emplace_back(std::thread(single_search));
        }
        for (int i = 0; i < num_of_threads; i++){
            threads[i].join();
        }
        if (depth > 1){
            float bf = static_cast<float>(node_count_at_depth) / node_count_last;
            std::cout << "branching factor at depth " << depth << ": " << bf << std::endl;
        }
        node_count_last = node_count_at_depth;
        node_count_res += node_count_at_depth;

        //Stopping if there is no time to reach next depth
        std::chrono::high_resolution_clock::time_point end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - begin;
        if (time && duration > *time / 2){
            stop.store(true, std::memory_order_relaxed);
        }
        if (stop.load()){
            break;
        }
    }
    stop.store(true);
    if (timer_thread.joinable()){
        timer_thread.join();
    }
    std::chrono::high_resolution_clock::time_point end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = end - begin;
    return IDSResult(search_res, reached_depth, duration, node_count_res);
}
void listen(){
    TranspositionTable transposition_table;
    std::optional<Board> board; 
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "uci") {
            std::cout << "id name JozaEngine PRO\n";
            std::cout << "id author Joza\n";
            std::cout << "uciok\n";
        }
        else if (line == "isready") {
            std::cout << "readyok\n";
        }
        else if (line.rfind("position", 0) == 0) {
            std::istringstream iss(line);
            std::string token;
            iss >> token;
            
            iss >> token;
            if (token == "startpos") {
                board = board_startpos(ZobristNumbers::random());
            }
            else if (token == "fen") {
                std::stringstream fen;
                for (int i = 0; i < 6; i++) {
                    std::string fen_token;
                    iss >> fen_token;
                    fen << fen_token;
                    if (i < 5){
                        fen << " ";
                    }
                }
                board = board_from_fen(fen.str(), ZobristNumbers::random());
            }
            while (iss >> token) {
                if (token == "moves") {
                    continue;
                }
                MoveAny move = board_find_move_by_lan(token, *board);
                std::visit([&board](auto&& move){
                    if constexpr (std::is_same_v<typeof(move), std::monostate>){
                        std::cerr << "bullshit move not possible on board" << std::endl;
                    } else {
                        board->make_move(move); // I shouldn't trust that this is legal nor that it isn't monostate.
                    }
                }, move);
            }
        }
        else if (line == "ucinewgame") {
            transposition_table.clear();
        }
        else if (line.rfind("go", 0) == 0) {
            std::istringstream iss(line);
            std::string token;
            std::optional<std::chrono::duration<double>> time;
            while(iss >> token){
                if (
                    (board->get_current_player() == Player::white && token == "wtime") ||
                    (board->get_current_player() == Player::black && token == "btime") 
                ){
                    iss >> token;
                    double time_left = std::stoi(token) / 1000.0f;
                    time = std::chrono::duration<double>(time_left / 20);
                }
                if (
                    (board->get_current_player() == Player::white && token == "winc") ||
                    (board->get_current_player() == Player::black && token == "binc") 
                ){
                    iss >> token;
                    double increment = std::stoi(token) / 1000.0f;
                    if (time){
                        *time = *time + std::chrono::duration<double>(increment / 2);
                    }
                }
            }
            IDSResult res = ids(*board, transposition_table, 6,
                std::nullopt, time);
            std::cout << "bestmove " << move_lan(res.res.move, false) <<
            " " << res.res.eval << std::endl;
            std::cout << "Reached depth: " << res.reached_depth << std::endl;
            std::cout << "Time: " << res.time << std::endl;
            std::cout << "Node count: " << res.node_count << std::endl;
            //std::cout << most_collisions << "lel\n";
            /*int index = board->get_hash() >> (64 - ZOBRIST_BITS);
            std::cout << moveany_str(transposition_table.table[index].best_move) << std::endl;
            std::cout << transposition_table.table[index].type << std::endl;
            std::visit([&](auto&& move) {
                board->make_move(move);
            }, res.move);
            board->print();
            index = board->get_hash() >> (64 - ZOBRIST_BITS);
            std::cout << moveany_str(transposition_table.table[index].best_move) << std::endl;
            std::cout << transposition_table.table[index].type << std::endl;*/
            //old_pv.print();
        }
        else if (line == "stop") {
            // Stop search early
        } else if (line == "test"){
            /*Board board = board_from_fen("2r5/2r2R2/8/8/8/7k/2Q5/7K w - - 0 1", ZobristNumbers::random());
            AttackMasks masks{};
            board.gen_attack_masks(masks);
            std::cout << "SEE: " << see(board, 53, 50, masks[50]) << std::endl;*/
            //bitboard_draw(masks[42], 42);
            std::ofstream file("logs/log2.txt");
            if (!file){
                std::cout << "File bad!" << std::endl;
            }
            ids_time_test(6, 0, file);
            file.close();
        } else if (line == "testsee"){
            Board board = board_from_fen("rn5r/pkpp2pp/8/1p1Pp3/4Q3/3P4/P3NbPP/RN1qBK1R w - - 0 22", ZobristNumbers::random());
            AttackMasks masks;
            board.gen_attack_masks(masks);
            std::cout << see(board, square_to_bitboard(5), square_to_bitboard(13), masks) << std::endl;
        }
        else if (line == "quit") {
            break;
        }
    }
}