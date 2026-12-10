#pragma once

#include "idict.h"
#include "dict_config.h"
#include <memory>

template <typename Key, typename Value>
std::unique_ptr<IDict<Key, Value>> MakeDict() {
    return std::make_unique<
        DictImplementation<Key, Value>
    >();
}