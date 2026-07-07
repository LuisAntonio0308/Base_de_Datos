#pragma once
#include "operator.h"
#include <functional>
#include <vector>
#include <string>

using JoinPredicate = std::function<bool(const std::string& left, const std::string& right)>;

// Nested Loop Join: materializa el lado derecho una vez en open(), y lo
// recorre completo por cada fila del lado izquierdo. Sirve para
// cualquier predicado — es el fallback cuando no hay índice.
// Complejidad: O(|left| * |right|).
class NestedLoopJoinOperator : public Operator {
public:
    NestedLoopJoinOperator(Operator* left, Operator* right, JoinPredicate pred)
        : left_(left), right_(right), pred_(pred) {}

    void open() override;
    bool next(std::string& out_row) override;
    void close() override;

private:
    Operator*     left_;
    Operator*     right_;
    JoinPredicate pred_;

    std::string              current_left_;
    bool                      has_left_ = false;
    std::vector<std::string> right_rows_;
    size_t                    right_pos_ = 0;
};
