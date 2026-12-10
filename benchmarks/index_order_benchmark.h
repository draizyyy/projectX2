#pragma once

#include <algorithm>
#include <memory>
#include <numeric>
#include <random>
#include "search/file_index.h"
#include "search_benchmark.h"

struct IndexOrderResult {
    double ascending_ms = 0;
    double descending_ms = 0;
    double random_ms = 0;

    void Add(const IndexOrderResult& other) {
        ascending_ms += other.ascending_ms;
        descending_ms += other.descending_ms;
        random_ms += other.random_ms;
    }

    void Divide(std::size_t count) {
        ascending_ms /= count;
        descending_ms /= count;
        random_ms /= count;
    }
};

inline IndexOrderResult RunIndexOrderBenchmark(
    std::size_t count,
    unsigned seed,
    std::size_t run
) {
    struct Entry {
        std::string name;
        std::string path;
    };

    auto entries = std::make_unique<Entry[]>(count);
    auto order = std::make_unique<std::size_t[]>(count);

    for (std::size_t i = 0; i < count; ++i) {
        entries[i].name =
            "file_" + std::to_string(i) + ".txt";

        entries[i].path =
            "/Benchmark/folder_" +
            std::to_string(i / 100) + "/" +
            entries[i].name;
    }

    std::sort(
        entries.get(),
        entries.get() + count,
        [](const Entry& a, const Entry& b) {
            return a.name < b.name;
        }
    );

    std::mt19937 rng(seed);

    auto measure = [&](int type) {
        std::iota(
            order.get(),
            order.get() + count,
            std::size_t{0}
        );

        if (type == 1) {
            std::reverse(
                order.get(),
                order.get() + count
            );
        }

        if (type == 2) {
            std::shuffle(
                order.get(),
                order.get() + count,
                rng
            );
        }

        FileIndex index;

        double time = MeasureMilliseconds([&]() {
            for (std::size_t i = 0; i < count; ++i) {
                const auto& entry = entries[order[i]];

                index.Add(entry.name, entry.path);
            }
        });

        if (index.GetCount() != count) {
            throw std::logic_error(
                "Ошибка построения индекса"
            );
        }

        return time;
    };

    IndexOrderResult result;

    for (int i = 0; i < 3; ++i) {
        int type = static_cast<int>((run + i) % 3);

        double time = measure(type);

        if (type == 0) {
            result.ascending_ms = time;
        } else if (type == 1) {
            result.descending_ms = time;
        } else {
            result.random_ms = time;
        }
    }

    return result;
}