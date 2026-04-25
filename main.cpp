#include <iostream>
#include <vector>
#include <fstream>
#include <cmath>
#include <limits>
#include <omp.h>
#include <iomanip>

#ifndef SCHED_TYPE
#define SCHED_TYPE static
#endif

struct Point {
    double x, y;
    int cluster;
};

inline double get_distance(Point p, Point c) {
    return (p.x - c.x) * (p.x - c.x) + (p.y - c.y) * (p.y - c.y);
}

int main(int argc, char* argv[]) {
    if (argc < 6) {
        std::cout << "Utilizzo: " << argv[0] << " <in> <out> <N> <K> <T>" << std::endl;
        return 1;
    }

    std::string input_path = argv[1];
    std::string output_path = argv[2];
    int N = std::stoi(argv[3]);
    int K = std::stoi(argv[4]);
    int num_threads = std::stoi(argv[5]);

    std::vector<Point> points(N);
    std::vector<Point> centroids(K);

    // Lettura file
    std::ifstream infile(input_path);
    if (!infile) return 1;
    for (int i = 0; i < N; ++i) {
        infile >> points[i].x >> points[i].y;
        points[i].cluster = -1;
    }
    infile.close();

    for (int i = 0; i < K; ++i) centroids[i] = points[i];

    double start_time = omp_get_wtime();
    bool changed = true;
    int iter = 0;
    const int MAX_ITER = 500;

    while (changed && iter < MAX_ITER) {
        changed = false;
        int total_changes = 0;

        // Fase 1: Assegnazione (Reduction su variabile condivisa)
        #pragma omp parallel for reduction(+:total_changes) num_threads(num_threads) schedule(SCHED_TYPE)
        for (int i = 0; i < N; ++i) {
            double min_dist = std::numeric_limits<double>::max();
            int best_cluster = 0;
            for (int j = 0; j < K; ++j) {
                double d = get_distance(points[i], centroids[j]);
                if (d < min_dist) { min_dist = d; best_cluster = j; }
            }
            if (points[i].cluster != best_cluster) {
                points[i].cluster = best_cluster;
                total_changes++;
            }
        }
        if (total_changes > 0) changed = true;

        // Fase 2: Aggiornamento Centroidi (Confronto Shared vs Private)
        std::vector<double> new_sum_x(K, 0.0), new_sum_y(K, 0.0);
        std::vector<int> new_counts(K, 0);

#ifdef TEST_SHARED
        // STUDIO: Variabili Condivise (Shared con Atomic)
        #pragma omp parallel for num_threads(num_threads) schedule(SCHED_TYPE)
        for (int i = 0; i < N; ++i) {
            int c = points[i].cluster;
            #pragma omp atomic
            new_sum_x[c] += points[i].x;
            #pragma omp atomic
            new_sum_y[c] += points[i].y;
            #pragma omp atomic
            new_counts[c]++;
        }
#else
        // STUDIO: Variabili Private (Local Copy con Critical finale)
        #pragma omp parallel num_threads(num_threads)
        {
            std::vector<double> local_sum_x(K, 0.0), local_sum_y(K, 0.0);
            std::vector<int> local_counts(K, 0);

            #pragma omp for schedule(SCHED_TYPE)
            for (int i = 0; i < N; ++i) {
                int c = points[i].cluster;
                local_sum_x[c] += points[i].x;
                local_sum_y[c] += points[i].y;
                local_counts[c]++;
            }

            #pragma omp critical
            {
                for (int j = 0; j < K; ++j) {
                    new_sum_x[j] += local_sum_x[j];
                    new_sum_y[j] += local_sum_y[j];
                    new_counts[j] += local_counts[j];
                }
            }
        }
#endif

        for (int j = 0; j < K; ++j) {
            if (new_counts[j] > 0) {
                centroids[j].x = new_sum_x[j] / new_counts[j];
                centroids[j].y = new_sum_y[j] / new_counts[j];
            }
        }
        iter++;
    }

    double end_time = omp_get_wtime();
    std::cout << "Tempo: " << std::fixed << std::setprecision(6) << (end_time - start_time) << "s" << std::endl;

    // Scrittura Output
    std::ofstream outfile(output_path);
    if (outfile.is_open()) {
        outfile << "K-Means Parallel Report\nIterazioni: " << iter << "\nCentroidi:\n";
        for (int j = 0; j < K; ++j)
            outfile << j << ": " << centroids[j].x << ", " << centroids[j].y << "\n";
        outfile.close();
    }
    return 0;
}