#pragma once
#include <cstddef>
#include <functional>
#include <optional>

template <typename Key, typename Value>
class IDict {
public:
    virtual ~IDict() = default;
    virtual bool Insert(const Key& key, const Value& value) = 0;
    virtual bool Remove(const Key& key) = 0;
    virtual std::optional<Value> Find(const Key& key) const = 0;
    virtual bool Contains(const Key& key) const = 0;
    virtual void ForEach(const std::function<void(const Key&, const Value&)>& func) const = 0;
    virtual std::size_t size() const = 0;
    virtual void Clear() = 0;

    bool empty() const { return size() == 0; }
};
