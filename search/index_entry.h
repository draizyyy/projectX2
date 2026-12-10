#pragma once

#include <string>
#include <memory>
#include "tree_lib/ternary_tree.h"

struct IndexEntry {
    std::string name;
    std::shared_ptr<TernaryTree<std::string>> paths;

    bool operator<(const IndexEntry& other) const {
        return name < other.name;
    }

    bool operator>(const IndexEntry& other) const {
        return name > other.name;
    }

    bool operator==(const IndexEntry& other) const {
        return name == other.name;
    }
};