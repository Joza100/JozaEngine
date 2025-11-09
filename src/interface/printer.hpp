#pragma once
#include "chess/search.hpp"
#include <fstream>

class Printer {
private:
    bool print_to_console;
    std::ofstream& file;
public:
    Printer(bool print_to_console, std::ofstream& file);
    void print_bestmove(SearchResult res);
};