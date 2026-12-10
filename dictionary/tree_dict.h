#pragma once
#include "idict.h"
#include "tree_lib/ternary_tree.h"
#include <memory>

template <typename Key, typename Value>
struct DictRecord {
    Key key;
    std::optional<Value> value;
};

template <typename Key, typename Value>
struct DictRecordCompare {
    bool operator()(const DictRecord<Key, Value>& a,
                    const DictRecord<Key, Value>& b) const {
        return std::less<Key>{}(a.key, b.key);
    }
};

template <typename Key, typename Value>
class TreeDict : public IDict<Key, Value> {
private:
    using Record = DictRecord<Key, Value>;
    TernaryTree<Record, DictRecordCompare<Key, Value>> tree_;

public:
    bool Insert(const Key& key, const Value& value) override {
        auto count = tree_.size();
        tree_.Insert({key, value});
        return tree_.size() > count;
    }

    bool Remove(const Key& key) override {
        return tree_.Remove({key, std::nullopt});
    }

    std::optional<Value> Find(const Key& key) const override {
        auto record = tree_.Find({key, std::nullopt});
        return record ? record->value : std::nullopt;
    }

    bool Contains(const Key& key) const override {
        return tree_.Contains({key, std::nullopt});
    }

    void ForEach(const std::function<void(const Key&, const Value&)>& func) const override {
        tree_.ForEach([&](const Record& record) {
            func(record.key, *record.value);
        });
    }

    std::size_t size() const override { return tree_.size(); }
    void Clear() override { tree_ = TernaryTree<Record, DictRecordCompare<Key, Value>>{}; }
};

template <typename Key, typename Value>
std::unique_ptr<IDict<Key, Value>> MakeDict() {
    return std::make_unique<TreeDict<Key, Value>>();
}
