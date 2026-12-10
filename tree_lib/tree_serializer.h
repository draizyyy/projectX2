#pragma once

#include "ternary_tree.h"

#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>

template <typename T>
class TreeSerializer {
private:
    using Node = typename TernaryTree<T>::Node;

    static void SerializeNode(
        const Node* node,
        std::ostream& output
    ) {
        if (!node) {
            output << "_";
            return;
        }

        output << "[" << node->first_key;

        if (node->second_key) {
            output << ", " << *node->second_key;
        }

        output << "](";
        SerializeNode(node->left.get(), output);
        output << ")";

        if (node->second_key) {
            output << "(";
            SerializeNode(node->middle.get(), output);
            output << ")";
        }

        output << "(";
        SerializeNode(node->right.get(), output);
        output << ")";
    }

    static void Expect(std::istream& input, char expected) {
        input >> std::ws;

        if (input.get() != expected) {
            throw std::invalid_argument(
                std::string("Ожидался символ: ") + expected
            );
        }
    }

    static T ReadKey(std::istream& input) {
        input >> std::ws;

        std::string token;

        while (input.peek() != EOF &&
               input.peek() != ',' &&
               input.peek() != ']') {
            token += char(input.get());
        }

        std::istringstream parser(token);
        T value{};

        if (!(parser >> value)) {
            throw std::invalid_argument("Неверный ключ");
        }

        parser >> std::ws;

        if (!parser.eof()) {
            throw std::invalid_argument("Неверный ключ");
        }

        return value;
    }

    static std::shared_ptr<Node> ReadChild(
        std::istream& input,
        int depth,
        int& leaf_depth
    ) {
        Expect(input, '(');

        auto child = DeserializeNode(
            input, depth + 1, leaf_depth
        );

        Expect(input, ')');

        return child;
    }

    static std::shared_ptr<Node> DeserializeNode(
        std::istream& input,
        int depth,
        int& leaf_depth
    ) {
        input >> std::ws;

        if (input.peek() == '_') {
            input.get();
            return nullptr;
        }

        Expect(input, '[');

        T first = ReadKey(input);
        std::optional<T> second;

        if (input.peek() == ',') {
            input.get();
            second = ReadKey(input);
        }

        Expect(input, ']');

        auto node = second
            ? std::make_shared<Node>(first, *second)
            : std::make_shared<Node>(first);

        if (second && !(first < *second)) {
            throw std::invalid_argument("Неверный ключ order");
        }

        node->left = ReadChild(input, depth, leaf_depth);

        if (second) {
            node->middle = ReadChild(
                input, depth, leaf_depth
            );
        }

        node->right = ReadChild(input, depth, leaf_depth);

        bool is_leaf = !node->left &&
                       !node->middle &&
                       !node->right;

        if (!is_leaf &&
            (!node->left ||
             !node->right ||
             (second && !node->middle))) {
            throw std::invalid_argument("Неполный внутренний узел");
        }

        if (is_leaf) {
            if (leaf_depth == -1) {
                leaf_depth = depth;
            } else if (leaf_depth != depth) {
                throw std::invalid_argument("Листья на разных уровнях");
            }
        }

        return node;
    }

public:
    static void Serialize(
        const TernaryTree<T>& tree,
        std::ostream& output
    ) {
        if (tree.empty()) {
            output << "{}";
        } else {
            SerializeNode(tree.root_.get(), output);
        }
    }

    static TernaryTree<T> Deserialize(
        std::istream& input
    ) {
        TernaryTree<T> result;

        input >> std::ws;

        if (input.eof()) {
            return result;
        }

        if (input.peek() == '{') {
            Expect(input, '{');
            Expect(input, '}');
        } else {
            int leaf_depth = -1;

            result.root_ = DeserializeNode(
                input, 0, leaf_depth
            );
        }

        input >> std::ws;

        if (!input.eof() || input.bad()) {
            throw std::invalid_argument("Лишние символы в конце потока");
        }

        if (!result.ValidateKeyOrder(
                result.root_.get(),
                std::nullopt,
                std::nullopt)) {
            throw std::invalid_argument("Ключи узла не по возрастанию");
        }

        result.size_ = result.CountKeysRecursive(
            result.root_.get()
        );

        return result;
    }
};