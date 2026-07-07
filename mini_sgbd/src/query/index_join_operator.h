#pragma once
#include "operator.h"
#include "../buffer/buffer_manager.h"
#include "../storage/slot_directory.h"
#include "../index/btree.h"
#include <functional>

using KeyExtractor = std::function<int32_t(const std::string& left_row)>;

// Index Nested Loop Join: por cada fila izquierda, busca la clave
// directamente en un B+Tree que indexa la tabla derecha, en vez de
// escanearla entera. Esto es lo que pide la consigna: "uso del índice
// B+Tree para optimizar consultas".
// Complejidad: O(|left| * log(|right|)) en vez de O(|left| * |right|).
class IndexNestedLoopJoinOperator : public Operator {
public:
    IndexNestedLoopJoinOperator(Operator* left, BufferManager& right_bm,
                                 BTree& right_index, KeyExtractor key_fn)
        : left_(left), right_bm_(right_bm), right_index_(right_index), key_fn_(key_fn) {}

    void open() override { left_->open(); }

    bool next(std::string& out_row) override {
        std::string lrow;
        while (left_->next(lrow)) {
            int32_t key = key_fn_(lrow);
            auto rid_opt = right_index_.search(key);
            if (!rid_opt.has_value()) continue; // sin match

            Page* p = right_bm_.fetch_page(rid_opt->page_id);
            uint16_t len;
            const char* rec = SlotDirectory::get(*p, rid_opt->slot_id, len);
            if (rec == nullptr) {
                right_bm_.unpin_page(rid_opt->page_id, false);
                continue; // RID obsoleto (fila eliminada)
            }
            std::string rrow(rec, len);
            right_bm_.unpin_page(rid_opt->page_id, false);

            out_row = lrow + "," + rrow;
            return true;
        }
        return false;
    }

    void close() override { left_->close(); }

private:
    Operator*      left_;
    BufferManager& right_bm_;
    BTree&         right_index_;
    KeyExtractor   key_fn_;
};
