#pragma once
#include "operator.h"
#include <functional>

using Predicate = std::function<bool(const std::string& row)>;

// σ (sigma): deja pasar solo las filas del hijo que cumplen el predicado.
class SelectOperator : public Operator {
public:
    SelectOperator(Operator* child, Predicate pred) : child_(child), pred_(pred) {}

    void open() override { child_->open(); }

    bool next(std::string& out_row) override {
        while (child_->next(out_row)) {
            if (pred_(out_row)) return true;
        }
        return false;
    }

    void close() override { child_->close(); }

private:
    Operator* child_;
    Predicate pred_;
};
