#pragma once

#include <cmath>
#include <memory>
#include <random>
#include "data_generator.h"
#include "search_benchmark.h"
#include "index_order_benchmark.h"

struct BenchmarkPoint {
    std::size_t count = 0;

    double unique_build_ms = 0;
    double repeated_build_ms = 0;

    BenchmarkResult existing;
    BenchmarkResult missing;
    BenchmarkResult repeated;

    IndexOrderResult orders;
};

template <typename Func>
void RunBenchmarkSeries(
    const std::filesystem::path& source,
    std::size_t repetitions,
    Func&& func
) {
    if (repetitions == 0) {
        throw std::invalid_argument(
            "Количество запросов должно быть больше нуля"
        );
    }

    const int points = 20;
    const int repeats = 5;

    for (int i = 0; i < points; ++i) {
        double exponent = 2.0 + 3.0 * i / (points - 1);

        std::size_t count = static_cast<std::size_t>(
            std::round(std::pow(10.0, exponent))
        );

        BenchmarkPoint point;
        point.count = count;

        for (int run = 0; run < repeats; ++run) {
            unsigned seed = 12345 + i * repeats + run;

            std::mt19937 rng(seed);

            std::uniform_int_distribution<std::size_t>
                distribution(0, count - 1);

            auto existing =
                std::make_unique<std::string[]>(repetitions);

            auto missing =
                std::make_unique<std::string[]>(repetitions);

            auto repeated =
                std::make_unique<std::string[]>(repetitions);

            for (std::size_t j = 0; j < repetitions; ++j) {
                std::size_t number = distribution(rng);

                existing[j] =
                    "file_" + std::to_string(number) + ".txt";

                missing[j] =
                    "missing_" + std::to_string(number) + ".txt";

                repeated[j] =
                    "file_" + std::to_string(number % 100) + ".txt";
            }

            bool indexed_first = (i + run) % 2 != 0;

            {
                VirtualFileSystem fs;

                GenerateData(fs, source, count);

                point.unique_build_ms +=
                    MeasureMilliseconds([&]() {
                        fs.BuildIndex();
                    });

                auto search_existing = [&]() {
                    point.existing.Add(
                        RunSearchBenchmark(
                            fs,
                            existing.get(),
                            repetitions,
                            indexed_first
                        )
                    );
                };

                auto search_missing = [&]() {
                    point.missing.Add(
                        RunSearchBenchmark(
                            fs,
                            missing.get(),
                            repetitions,
                            !indexed_first
                        )
                    );
                };

                if (indexed_first) {
                    search_missing();
                    search_existing();
                } else {
                    search_existing();
                    search_missing();
                }
            }

            {
                VirtualFileSystem fs;

                GenerateData(fs, source, count, true);

                point.repeated_build_ms +=
                    MeasureMilliseconds([&]() {
                        fs.BuildIndex();
                    });

                point.repeated.Add(
                    RunSearchBenchmark(
                        fs,
                        repeated.get(),
                        repetitions,
                        indexed_first
                    )
                );
            }

            point.orders.Add(
                RunIndexOrderBenchmark(count, seed, run)
            );
        }

        point.unique_build_ms /= repeats;
        point.repeated_build_ms /= repeats;

        point.existing.Divide(repeats);
        point.missing.Divide(repeats);
        point.repeated.Divide(repeats);

        point.orders.Divide(repeats);

        func(point);
    }
}