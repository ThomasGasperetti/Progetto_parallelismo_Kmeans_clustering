#include <iostream>
#include <fstream>
#include <random>

int main() {
    std::ofstream out("data/input.txt");
    std::mt19937 gen(42); 
    std::uniform_real_distribution<> dis(0, 1000);
    int N = 10000000; // 10 milioni di punti
    for (int i = 0; i < N; ++i) {
        out << dis(gen) << " " << dis(gen) << "\n";
    }
    return 0;
}