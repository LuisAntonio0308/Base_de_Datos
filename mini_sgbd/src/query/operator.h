#pragma once
#include <string>

// Modelo de Iterador (Volcano). Cada fila es un std::string con
// columnas separadas por coma (ej: "1,Ana,18"), igual de simple que
// los registros que ya insertás con SlotDirectory en tus tests.
class Operator {
public:
    virtual ~Operator() = default;
    virtual void open() = 0;
    virtual bool next(std::string& out_row) = 0; // false = no hay más filas
    virtual void close() = 0;
};
