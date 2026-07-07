#pragma once
#include <string>
#include <vector>
#include <sstream>

// "1,Ana,18" -> {"1", "Ana", "18"}
inline std::vector<std::string> csv_split(const std::string& row) {
    std::vector<std::string> fields;
    std::stringstream ss(row);
    std::string field;
    while (std::getline(ss, field, ',')) fields.push_back(field);
    return fields;
}

// {"Ana", "18"} -> "Ana,18"
inline std::string csv_join(const std::vector<std::string>& fields) {
    std::string out;
    for (size_t i = 0; i < fields.size(); i++) {
        out += fields[i];
        if (i + 1 < fields.size()) out += ",";
    }
    return out;
}
