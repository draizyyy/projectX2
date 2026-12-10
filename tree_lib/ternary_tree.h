#pragma once

#include <stdexcept>
#include <cctype>
#include <memory>
#include <utility>
#include <optional>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>

enum class TraversalOrder {
    InOrder,
    PreOrder,
    PostOrder
};

template <typename T>
class TreeSerializer;

template <typename T, typename Compare = std::less<T>>
class TernaryTree {
private:
    friend class TreeSerializer<T>;

    struct Node {
        T first_key;          
        std::optional<T> second_key;  

        std::shared_ptr<Node> left;
        std::shared_ptr<Node> middle;
        std::shared_ptr<Node> right;

        Node(T k1) : first_key(std::move(k1)) {}

        Node(T k1, T k2) : first_key(std::move(k1)),second_key(std::move(k2)) {}
    };

    static bool Less(const T& a, const T& b) {
        return Compare{}(a, b);
    }

    static bool Equal(const T& a, const T& b) {
        return !Less(a, b) && !Less(b, a);
    }

    std::shared_ptr<Node> root_;
    std::size_t size_ = 0;

    std::shared_ptr<Node> SplitNode(std::shared_ptr<Node>& current, T new_key, 
        std::shared_ptr<Node> left_new = nullptr, std::shared_ptr<Node> right_new = nullptr) 
    {
        T keys[3] = {current->first_key, *current->second_key, new_key};
        if (Less(keys[2], keys[1])) {
            std::swap(keys[1], keys[2]);
        }
        if (Less(keys[1], keys[0])) {
            std::swap(keys[0], keys[1]);
        }   

        T min = keys[0], mid = keys[1], max = keys[2];
        auto promoted_node = std::make_shared<Node>(mid);
        auto right_node = std::make_shared<Node>(max);

        std::shared_ptr<Node> children[4];

        if (Less(new_key, current->first_key)) {
            children[0] = std::move(left_new);
            children[1] = std::move(right_new);
            children[2] = std::move(current->middle);
            children[3] = std::move(current->right);
        } else if (Less(new_key, *current->second_key)) {
            children[0] = std::move(current->left);
            children[1] = std::move(left_new);
            children[2] = std::move(right_new);
            children[3] = std::move(current->right);
        }  else {
            children[0] = std::move(current->left);
            children[1] = std::move(current->middle);
            children[2] = std::move(left_new);
            children[3] = std::move(right_new);
        }

        current->first_key = min;
        current->second_key.reset();
        current->left = std::move(children[0]);
        current->right = std::move(children[1]);
        current->middle = nullptr;
        right_node->left = std::move(children[2]);
        right_node->right = std::move(children[3]);
        right_node->middle = nullptr;
        promoted_node->left = std::move(current);
        promoted_node->right = std::move(right_node);
        return promoted_node; 
    }

    std::shared_ptr<Node> InsertRecursive(std::shared_ptr<Node>& current, T value) {
        if (Equal(value, current->first_key) || (current->second_key && Equal(value, *current->second_key))) {
            return nullptr;
        }
        if (!current->left) {
            size_++;
            if (!current->second_key) {
                if (Less(value, current->first_key)) {
                    current->second_key = std::move(current->first_key);
                    current->first_key = std::move(value);
                } else {
                    current->second_key = std::move(value);
                }
                return nullptr;
            }  
            else {
                return SplitNode(current, std::move(value)); 
            }
        }
        
        std::shared_ptr<Node> promoted = nullptr;

        if (Less(value, current->first_key)) {
            promoted = InsertRecursive(current->left, value);
        } else if (current->second_key && Less(value, *current->second_key)) {
            promoted = InsertRecursive(current->middle, value);
        } else {
            promoted = InsertRecursive(current->right, value);
        }
        
        if (!promoted) {
            return nullptr;
        }

        if (!current->second_key) {
            if (Less(promoted->first_key, current->first_key)) {
                current->second_key = std::move(current->first_key);
                current->first_key = std::move(promoted->first_key);
                current->left = std::move(promoted->left);
                current->middle = std::move(promoted->right); 
            } else {
                current->second_key = std::move(promoted->first_key);
                current->middle = std::move(promoted->left);
                current->right = std::move(promoted->right);
            }
            return nullptr; 
        } else {
            return SplitNode(current, promoted->first_key, std::move(promoted->left), std::move(promoted->right));
        }
    }

    const Node* FindNodeRecursive(const Node* current, const T& value) const {
        if (!current) return nullptr;
        if (Equal(current->first_key, value) || (current->second_key && Equal(*current->second_key, value)))
            return current;
        if (Less(value, current->first_key)) return FindNodeRecursive(current->left.get(), value);
        if (current->second_key && Less(value, *current->second_key))
            return FindNodeRecursive(current->middle.get(), value);
        return FindNodeRecursive(current->right.get(), value);
    }

    std::shared_ptr<Node> CloneSubtree(const Node* current) const {
        if (!current) return nullptr;
        auto copy = current->second_key ? std::make_shared<Node>(current->first_key, *current->second_key)
            : std::make_shared<Node>(current->first_key);
        copy->left = CloneSubtree(current->left.get());
        copy->middle = CloneSubtree(current->middle.get());
        copy->right = CloneSubtree(current->right.get());
        return copy;
    }

    bool AreSubtreesEqual(const Node* a, const Node* b) const {
        if (!a || !b) return a == b;
        if (!(Equal(a->first_key, b->first_key))) return false;
        if (static_cast<bool>(a->second_key) != static_cast<bool>(b->second_key)) return false;
        if (a->second_key && !(Equal(*a->second_key, *b->second_key))) return false;
        return AreSubtreesEqual(a->left.get(), b->left.get())
            && AreSubtreesEqual(a->middle.get(), b->middle.get())
            && AreSubtreesEqual(a->right.get(), b->right.get());
    }
    
    const Node* FindMinNode(const Node* node) const {
        if (!node) {
            return nullptr;
        }
        while (node->left) {
            node = node->left.get();
        }
        return node;
    }

    bool Rebalance(std::shared_ptr<Node>& parent, int child_index) {
        if (!parent) {
            return false;
        }
        std::shared_ptr<Node> underflow_subtree;

        if (child_index == 0) {
            underflow_subtree = std::move(parent->left);
        } else if (child_index == 1) {
            underflow_subtree = std::move(parent->middle);
        } else {
            underflow_subtree = std::move(parent->right);
        }

        if (child_index == 0) {
            std::shared_ptr<Node>& donor =
                parent->second_key ? parent->middle : parent->right;

            if (!donor) {
                parent->left = std::move(underflow_subtree);
                return false;
            }

            if (donor->second_key) {
                T parent_key = std::move(parent->first_key);
                parent->first_key = std::move(donor->first_key);
                donor->first_key = std::move(*donor->second_key);
                donor->second_key.reset();
                if (!donor->left) {
                    parent->left = std::make_shared<Node>(std::move(parent_key));
                } else {
                    auto new_child = std::make_shared<Node>(std::move(parent_key));
                    new_child->left = std::move(underflow_subtree);
                    new_child->right = std::move(donor->left);
                    donor->left = std::move(donor->middle);
                    donor->middle = nullptr;
                    parent->left = std::move(new_child);
                }
                return false;
            }

            T parent_key = std::move(parent->first_key);
            if (!donor->left) {
                auto merged_node = std::make_shared<Node>(std::move(parent_key),
                std::move(donor->first_key));

                if (parent->second_key) {
                    parent->first_key = std::move(*parent->second_key);
                    parent->second_key.reset();
                    parent->left = std::move(merged_node);
                    parent->middle = nullptr;
                    return false;
                } else {
                    parent = std::move(merged_node);
                    return true;
                }
            } else {
                auto merged_node = std::make_shared<Node>(std::move(parent_key),
                std::move(donor->first_key));
                merged_node->left = std::move(underflow_subtree);
                merged_node->middle = std::move(donor->left);
                merged_node->right = std::move(donor->right);
                if (parent->second_key) {
                    parent->first_key = std::move(*parent->second_key);
                    parent->second_key.reset();
                    parent->left = std::move(merged_node);
                    parent->middle = nullptr;
                    return false;
                } else {
                    parent = std::move(merged_node);
                    return true;
                }
            }
        }

        if (child_index == 2) {
            std::shared_ptr<Node>& donor =
            parent->second_key ? parent->middle : parent->left;
            if (!donor) {
                parent->right = std::move(underflow_subtree);
                return false;
            }
            if (donor->second_key) {
                T parent_key;
                if (parent->second_key) {
                    parent_key = std::move(*parent->second_key);
                    parent->second_key = std::move(*donor->second_key);
                } else {
                    parent_key = std::move(parent->first_key);
                    parent->first_key = std::move(*donor->second_key);
                }
                donor->second_key.reset();
                if (!donor->left) {
                    parent->right = std::make_shared<Node>(std::move(parent_key));
                } else {
                    auto new_child = std::make_shared<Node>(std::move(parent_key));
                    new_child->left = std::move(donor->right);
                    new_child->right = std::move(underflow_subtree);
                    donor->right = std::move(donor->middle);
                    donor->middle = nullptr;
                    parent->right = std::move(new_child);
                }
                return false;
            }
            T parent_key;

            if (parent->second_key) {
                parent_key = std::move(*parent->second_key);
            } else {
                parent_key = std::move(parent->first_key);
            }
            if (!donor->left) {
                auto merged_node = std::make_shared<Node>(std::move(donor->first_key),
                std::move(parent_key));
                if (parent->second_key) {
                    parent->second_key.reset();
                    parent->right = std::move(merged_node);
                    parent->middle = nullptr;
                    return false;
                } else {
                    parent = std::move(merged_node);
                    return true;
                }
            } else {
                auto merged_node = std::make_shared<Node>(
                    std::move(donor->first_key),
                    std::move(parent_key)
                );
                merged_node->left = std::move(donor->left);
                merged_node->middle = std::move(donor->right);
                merged_node->right = std::move(underflow_subtree);

                if (parent->second_key) {
                    parent->second_key.reset();
                    parent->right = std::move(merged_node);
                    parent->middle = nullptr;
                    return false;
                } else {
                    parent = std::move(merged_node);
                    return true;
                }
            }
        }

        if (child_index == 1) {
            if (!parent->second_key) {
                parent->middle = std::move(underflow_subtree);
                return false;
            }
            std::shared_ptr<Node>& left = parent->left;
            std::shared_ptr<Node>& right = parent->right;
            if (!left || !right) {
                parent->middle = std::move(underflow_subtree);
                return false;
            }

            if (left->second_key) {
                T parent_key = std::move(parent->first_key);
                parent->first_key = std::move(*left->second_key);
                left->second_key.reset();
                if (!left->left) {
                    parent->middle = std::make_shared<Node>(std::move(parent_key));
                } else {
                    auto new_middle = std::make_shared<Node>(std::move(parent_key));
                    new_middle->left = std::move(left->right);
                    new_middle->right = std::move(underflow_subtree);
                    left->right = std::move(left->middle);
                    left->middle = nullptr;
                    parent->middle = std::move(new_middle);
                }
                return false;
            }

            if (right->second_key) {
                T parent_key = std::move(*parent->second_key);
                parent->second_key = std::move(right->first_key);
                right->first_key = std::move(*right->second_key);
                right->second_key.reset();

                if (!right->left) {
                    parent->middle = std::make_shared<Node>(std::move(parent_key));
                } else {
                    auto new_middle = std::make_shared<Node>(std::move(parent_key));
                    new_middle->left = std::move(underflow_subtree);
                    new_middle->right = std::move(right->left);
                    right->left = std::move(right->middle);
                    right->middle = nullptr;
                    parent->middle = std::move(new_middle);
                }
                return false;
            }

            T parent_key = std::move(parent->first_key);

            if (!left->left) {
                auto merged_node = std::make_shared<Node>(std::move(left->first_key), 
                std::move(parent_key));

                parent->first_key = std::move(*parent->second_key);
                parent->second_key.reset();
                parent->left = std::move(merged_node);
                parent->middle = nullptr;
                return false;
            } else {
                auto merged_node = std::make_shared<Node>(
                    std::move(left->first_key),
                    std::move(parent_key)
                );
                merged_node->left = std::move(left->left);
                merged_node->middle = std::move(left->right);
                merged_node->right = std::move(underflow_subtree);
                parent->first_key = std::move(*parent->second_key);
                parent->second_key.reset();
                parent->left = std::move(merged_node);
                parent->middle = nullptr;
                return false;
            }
        }
        return false;
    }

    bool RemoveRecursive(std::shared_ptr<Node>& current, T value) {
        if (!current) {
            return false;
        }

        int child_index = -1;
        bool found = false;
        bool is_second = false;

        if (Equal(value, current->first_key)) {
            found = true;
        } else if (current->second_key && Equal(value, *current->second_key)) {
            found = true;
            is_second = true;
        } else if (Less(value, current->first_key)) {
            child_index = 0;
        } else if (current->second_key && Less(value, *current->second_key)) {
            child_index = 1;
        } else {
            child_index = 2;
        }

        if (!current->left) {
            if (!found) {
                return false;
            }
            --size_;
            if (is_second) {
                current->second_key.reset();
                return false;
            }
            if (current->second_key) {
                current->first_key = std::move(*current->second_key);
                current->second_key.reset();
                return false;
            }
            current.reset();
            return true;
        }

        if (found) {
            std::shared_ptr<Node>* subtree = nullptr;
            int target_index = -1;

            if (is_second) {
                subtree = &current->right;
                target_index = 2;
            } else if (current->second_key) {
                subtree = &current->middle;
                target_index = 1;
            } else {
                subtree = &current->right;
                target_index = 2;
            }
            const Node* next_node = FindMinNode(subtree->get());
            if (!next_node) {
                return false;
            }
            T next_key = next_node->first_key;
            if (is_second) {
                current->second_key = next_key;
            } else {
                current->first_key = next_key;
            }
            bool needs_rebalance = RemoveRecursive(*subtree, next_key);
            if (needs_rebalance) {
                return Rebalance(current, target_index);
            }
            return false;
        }

        std::shared_ptr<Node>* child = nullptr;
        if (child_index == 0) {
            child = &current->left;
        } else if (child_index == 1) {
            child = &current->middle;
        } else {
            child = &current->right;
        }
        bool needs_rebalance = RemoveRecursive(*child, value);
        if (needs_rebalance) {
            return Rebalance(current, child_index);
        }
        return false;
    }

    // ключи -> левый -> средний -> правый
    template <typename Func>
    void PreOrderRecursive(const Node* node, Func& func) const {
        if (!node) return;
        func(node->first_key);

        if (node->second_key) {
            func(*node->second_key);
        }

        PreOrderRecursive(node->left.get(), func);
        PreOrderRecursive(node->middle.get(), func);
        PreOrderRecursive(node->right.get(), func);
    }

    // Л -> 1-ый ключ -> С -> 2-ой ключ -> П
    template <typename Func>
    void InOrderRecursive(const Node* node, Func& func) const {
        if (!node) return;

        InOrderRecursive(node->left.get(), func);
        func(node->first_key);

        if (node->second_key) {
            InOrderRecursive(node->middle.get(), func);
            func(*node->second_key);
        }

        InOrderRecursive(node->right.get(), func);
    }

    // Л -> С -> П -> ключи
    template <typename Func>
    void PostOrderRecursive(const Node* node, Func& func) const {
        if (!node) return;

        PostOrderRecursive(node->left.get(), func);

        if (node->second_key) {
            PostOrderRecursive(node->middle.get(), func);
        }

        PostOrderRecursive(node->right.get(), func);
        func(node->first_key);

        if (node->second_key) {
            func(*node->second_key);
        }
    }

    bool ValidateKeyOrder(const Node* current, std::optional<T> lower,
                             std::optional<T> upper) const {
        if (!current) return true;
        const T& k1 = current->first_key;
        if (lower && !(Less(*lower, k1))) return false;
        if (upper && !(Less(k1, *upper))) return false;
        if (!current->second_key) {
            return ValidateKeyOrder(current->left.get(), lower, k1)
                && ValidateKeyOrder(current->right.get(), k1, upper);
        }
        const T& k2 = *current->second_key;
        if (!(Less(k1, k2))) return false;
        if (lower && !(Less(*lower, k2))) return false;
        if (upper && !(Less(k2, *upper))) return false;
        return ValidateKeyOrder(current->left.get(), lower, k1)
            && ValidateKeyOrder(current->middle.get(), k1, k2)
            && ValidateKeyOrder(current->right.get(), k2, upper);
    }

    std::size_t CountKeysRecursive(const Node* current) const {
        if (!current) return 0;
        return 1 + (current->second_key ? 1 : 0)
             + CountKeysRecursive(current->left.get())
             + CountKeysRecursive(current->middle.get())
             + CountKeysRecursive(current->right.get());
    }
public:
    TernaryTree() = default;
    TernaryTree(const TernaryTree& other)
        : root_(CloneSubtree(other.root_.get())), size_(other.size_) {}
    TernaryTree(TernaryTree&& other) noexcept
        : root_(std::move(other.root_)), size_(other.size_) {
        other.size_ = 0;
    }

    TernaryTree& operator=(const TernaryTree& other) {
        if (this != &other) {
            root_ = CloneSubtree(other.root_.get());
            size_ = other.size_;
        }
        return *this;
    }
    TernaryTree& operator=(TernaryTree&& other) noexcept {
        if (this != &other) {
            root_ = std::move(other.root_);
            size_ = other.size_;
            other.size_ = 0;
        }
        return *this;
    }

    bool operator==(const TernaryTree& other) const {
        return AreSubtreesEqual(root_.get(), other.root_.get());
    }
    bool operator!=(const TernaryTree& other) const { return !(*this == other); }

    TernaryTree ExtractSubtree(const T& value) const {    
        TernaryTree result;
        result.root_ = CloneSubtree(FindNodeRecursive(root_.get(), value));
        result.size_ = CountKeysRecursive(result.root_.get());
        return result;
    }

    bool ContainsSubtree(const TernaryTree& other) const {
        if (!other.root_) return true;
        const Node* candidate = FindNodeRecursive(root_.get(), other.root_->first_key);
        return AreSubtreesEqual(candidate, other.root_.get());
    }

    bool Contains(const T& value) const {
        return FindNodeRecursive(root_.get(), value) != nullptr;
    }

    std::optional<T> Find(const T& value) const {
        const Node* node = FindNodeRecursive(root_.get(), value);

        if (!node) {
            return std::nullopt;
        }

        if (Equal(node->first_key, value)) {
            return node->first_key;
        }

        return node->second_key;
    }

    void Insert(T value) {
        if (!root_) {
            root_ = std::make_shared<Node>(std::move(value));
            size_++;
            return;
        }
        auto promoted_node = InsertRecursive(root_, std::move(value));

        if (promoted_node) {
            root_ = std::move(promoted_node);
        }
    }

    bool Remove(T value) {
        std::size_t old_size = size_;

        RemoveRecursive(root_, std::move(value));

        return size_ < old_size;
    }

    std::size_t size() const { 
        return size_; 
    }

    bool empty() const { 
        return !root_; 
    }

    template <typename Func>
    void ForEach(Func&& func, TraversalOrder order = TraversalOrder::InOrder) const {
        switch (order) {
            case TraversalOrder::InOrder:
                InOrderRecursive(root_.get(), func);
                break;

            case TraversalOrder::PreOrder:
                PreOrderRecursive(root_.get(), func);
                break;

            case TraversalOrder::PostOrder:
                PostOrderRecursive(root_.get(), func);
                break;
        }
    }
};
