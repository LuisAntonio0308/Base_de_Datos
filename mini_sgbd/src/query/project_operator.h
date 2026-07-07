#pragma once
#include "operator.h"
#include "csv_utils.h"
#include <vector>

// π (pi): reduce cada fila a las columnas indicadas por índice, en ese orden.
class ProjectOperator : public Operator {
public:
    ProjectOperator(Operator* child, std::vector<int> col_indices)
        : child_(child), cols_(col_indices) {}

    void open() override { child_->open(); }

    bool next(std::string& out_row) override {
        std::string row;
        if (!child_->next(row)) return false;

        auto fields = csv_split(row);
        std::vector<std::string> selected;
        for (int i : cols_) selected.push_back(fields[i]);
        out_row = csv_join(selected);
        return true;
    }

    void close() override { child_->close(); }

private:
    Operator*        child_;
    std::vector<int> cols_;
};
