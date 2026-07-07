#include "join_operator.h"

void NestedLoopJoinOperator::open() {
    left_->open();

    right_->open();
    right_rows_.clear();
    std::string row;
    while (right_->next(row)) right_rows_.push_back(row);
    right_->close();

    has_left_  = false;
    right_pos_ = 0;
}

bool NestedLoopJoinOperator::next(std::string& out_row) {
    while (true) {
        if (!has_left_) {
            if (!left_->next(current_left_)) return false;
            has_left_  = true;
            right_pos_ = 0;
        }

        while (right_pos_ < right_rows_.size()) {
            const std::string& r = right_rows_[right_pos_++];
            if (pred_(current_left_, r)) {
                out_row = current_left_ + "," + r; // concatenar columnas
                return true;
            }
        }

        has_left_ = false; // agotamos el derecho para esta fila -> siguiente
    }
}

void NestedLoopJoinOperator::close() {
    left_->close();
}
