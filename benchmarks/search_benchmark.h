#pragma once

#include <chrono>
#include <cstddef>
#include <stdexcept>
#include <string>
#include "filesystem/virtual_filesystem.h"

struct BenchmarkResult {
    double linear_search_us = 0;
    double indexed_search_us = 0;
    double matches = 0;

    void Add(const BenchmarkResult& other) {
        linear_search_us += other.linear_search_us;
        indexed_search_us += other.indexed_search_us;
        matches += other.matches;
    }

    void Divide(std::size_t count) {
        linear_search_us /= count;
        indexed_search_us /= count;
        matches /= count;
    }
};

template <typename Func>
double MeasureMilliseconds(Func&& func) {
    auto start = std::chrono::steady_clock::now();

    func();

    auto end = std::chrono::steady_clock::now();

    return std::chrono::duration<double, std::milli>(
        end - start
    ).count();
}

inline BenchmarkResult RunSearchBenchmark(
    VirtualFileSystem& fs,
    const std::string* names,
    std::size_t repetitions,
    bool indexed_first
) {
    if (repetitions == 0) {
        throw std::invalid_argument(
            "Количество запросов должно быть больше нуля"
        );
    }

    struct SearchStats {
        std::size_t matches = 0;
        std::size_t path_bytes = 0;
    };

    auto linear = [&](const std::string& name,
                      SearchStats& stats) {
        fs.SearchLinear(name, [&](const std::string& path) {
            ++stats.matches;
            stats.path_bytes += path.size();
        });
    };

    auto indexed = [&](const std::string& name,
                       SearchStats& stats) {
        auto paths = fs.SearchIndexed(name);

        if (paths) {
            paths->ForEach([&](const std::string& path) {
                ++stats.matches;
                stats.path_bytes += path.size();
            });
        }
    };

    auto check = [](const SearchStats& a,
                    const SearchStats& b) {
        if (a.matches != b.matches ||
            a.path_bytes != b.path_bytes) {
            throw std::logic_error(
                "Результаты поиска не совпадают"
            );
        }
    };

    SearchStats warm_linear;
    SearchStats warm_indexed;

    linear(names[0], warm_linear);
    indexed(names[0], warm_indexed);

    check(warm_linear, warm_indexed);

    SearchStats linear_stats;
    SearchStats indexed_stats;

    auto measure = [&](auto&& search, SearchStats& stats) {
        return MeasureMilliseconds([&]() {
            for (std::size_t i = 0; i < repetitions; ++i) {
                search(names[i], stats);
            }
        }) * 1000.0 / repetitions;
    };

    BenchmarkResult result;

    if (indexed_first) {
        result.indexed_search_us =
            measure(indexed, indexed_stats);

        result.linear_search_us =
            measure(linear, linear_stats);
    } else {
        result.linear_search_us =
            measure(linear, linear_stats);

        result.indexed_search_us =
            measure(indexed, indexed_stats);
    }

    check(linear_stats, indexed_stats);

    result.matches =
        static_cast<double>(indexed_stats.matches) / repetitions;

    return result;
}