#pragma once
#include "operator.h"
#include "../storage/disk_manager.h"
#include "../buffer/buffer_manager.h"

// Recorre secuencialmente todas las páginas del archivo y, dentro de
// cada una, todos sus slots vivos (SlotDirectory ya se encarga de
// saltear los tombstones de registros eliminados).
class ScanOperator : public Operator {
public:
    ScanOperator(DiskManager& disk, BufferManager& bm) : disk_(disk), bm_(bm) {}

    void open() override;
    bool next(std::string& out_row) override;
    void close() override;

private:
    DiskManager&   disk_;
    BufferManager& bm_;
    PageId         page_ = 0;
    SlotId         slot_ = 0;
};
