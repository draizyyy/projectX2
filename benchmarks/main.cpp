#include "benchmarks/benchmark_runner.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <windows.h>


int main() {
    SetConsoleOutputCP(CP_UTF8);

    std::ofstream csv("benchmark.csv");

    if (!csv) {
        std::cerr << "Не удалось открыть benchmark.csv\n";
        return 1;
    }

    csv << "N,unique_build,repeated_build,"
        << "existing_linear,existing_indexed,"
        << "missing_linear,missing_indexed,"
        << "repeated_linear,repeated_indexed,"
        << "ascending,descending,random\n";

    csv << std::fixed << std::setprecision(6);

    int point = 0;

    RunBenchmarkSeries(
        "benchmarks/main.cpp",
        1000,
        [&](const BenchmarkPoint& p) {
            csv << p.count << ","
                << p.unique_build_ms << ","
                << p.repeated_build_ms << ","
                << p.existing.linear_search_us << ","
                << p.existing.indexed_search_us << ","
                << p.missing.linear_search_us << ","
                << p.missing.indexed_search_us << ","
                << p.repeated.linear_search_us << ","
                << p.repeated.indexed_search_us << ","
                << p.orders.ascending_ms << ","
                << p.orders.descending_ms << ","
                << p.orders.random_ms << "\n";

            csv.flush();

            std::cout << "Точка " << ++point << "/20"
                      << ", N = " << p.count
                      << " — завершена" << std::endl;
        }
    );

    std::cout << "Результаты сохранены в benchmark.csv\n";

    return 0;
}