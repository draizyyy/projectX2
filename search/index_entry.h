#pragma once
#include "path_collection.h"
#include <memory>
#include <string>

struct IndexEntry {
    std::string name;
    std::shared_ptr<PathCollection> paths;
};
