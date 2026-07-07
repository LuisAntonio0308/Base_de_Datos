#include "../src/storage/disk_manager.h"
#include "../src/storage/slot_directory.h"
#include "../src/buffer/buffer_manager.h"
#include "../src/index/btree.h"
#include "../src/query/scan_operator.h"
#include "../src/query/select_operator.h"
#include "../src/query/project_operator.h"
#include "../src/query/join_operator.h"
#include "../src/query/index_join_operator.h"
#include "../src/query/csv_utils.h"
#include <iostream>
#include <cassert>
#include <chrono>

// Inserta una fila CSV en la última página disponible (crea una nueva
// si no entra), igual que hacía SlotDirectory::insert en tus tests.
RID insert_row(BufferManager& bm, PageId& last_page, const std::string& row) {
    if (last_page == INVALID_PAGE) {
        PageId pid;
        Page* p = bm.new_page(pid);
        int sid = SlotDirectory::insert(*p, row.data(), (uint16_t)row.size());
        last_page = pid;
        bm.unpin_page(pid, true);
        return RID{pid, (SlotId)sid};
    }
    Page* p = bm.fetch_page(last_page);
    int sid = SlotDirectory::insert(*p, row.data(), (uint16_t)row.size());
    if (sid >= 0) {
        bm.unpin_page(last_page, true);
        return RID{last_page, (SlotId)sid};
    }
    bm.unpin_page(last_page, false);
    PageId pid;
    Page* np = bm.new_page(pid);
    sid = SlotDirectory::insert(*np, row.data(), (uint16_t)row.size());
    last_page = pid;
    bm.unpin_page(pid, true);
    return RID{pid, (SlotId)sid};
}

// ── test_scan ────────────────────────────────────────────────────────
void test_scan() {
    std::cout << "=== test_scan ===\n";
    DiskManager dm("data/q_scan.db");
    BufferManager bm(dm, 10);
    PageId last = INVALID_PAGE;

    insert_row(bm, last, "1,Ana,18");
    insert_row(bm, last, "2,Luis,12");
    insert_row(bm, last, "3,Maria,20");

    ScanOperator scan(dm, bm);
    scan.open();
    std::string row;
    int count = 0;
    while (scan.next(row)) {
        std::cout << "  " << row << "\n";
        count++;
    }
    scan.close();

    assert(count == 3);
    std::cout << "[OK] scan devolvió las 3 filas\n\n";
}

// ── test_select ──────────────────────────────────────────────────────
void test_select() {
    std::cout << "=== test_select ===\n";
    DiskManager dm("data/q_select.db");
    BufferManager bm(dm, 10);
    PageId last = INVALID_PAGE;

    insert_row(bm, last, "1,Ana,18");
    insert_row(bm, last, "2,Luis,12");
    insert_row(bm, last, "3,Maria,20");

    ScanOperator scan(dm, bm);
    SelectOperator select(&scan, [](const std::string& row) {
        return std::stoi(csv_split(row)[2]) >= 15; // nota >= 15
    });

    select.open();
    std::string row;
    int count = 0;
    while (select.next(row)) {
        std::cout << "  " << row << "\n";
        count++;
    }
    select.close();

    assert(count == 2); // Ana y Maria
    std::cout << "[OK] select filtró correctamente (nota >= 15)\n\n";
}

// ── test_project ─────────────────────────────────────────────────────
void test_project() {
    std::cout << "=== test_project ===\n";
    DiskManager dm("data/q_project.db");
    BufferManager bm(dm, 10);
    PageId last = INVALID_PAGE;

    insert_row(bm, last, "1,Ana,18");
    insert_row(bm, last, "2,Luis,12");

    ScanOperator scan(dm, bm);
    ProjectOperator project(&scan, {1, 2}); // nombre, nota

    project.open();
    std::string row;
    assert(project.next(row));
    assert(row == "Ana,18");
    std::cout << "  " << row << "\n";
    assert(project.next(row));
    assert(row == "Luis,12");
    std::cout << "  " << row << "\n";
    assert(!project.next(row)); // no hay más filas
    project.close();

    std::cout << "[OK] project se quedó solo con nombre y nota\n\n";
}

// ── test_pipeline (Scan -> Select -> Project encadenados) ──────────────
void test_pipeline() {
    std::cout << "=== test_pipeline ===\n";
    DiskManager dm("data/q_pipeline.db");
    BufferManager bm(dm, 10);
    PageId last = INVALID_PAGE;

    insert_row(bm, last, "1,Ana,18");
    insert_row(bm, last, "2,Luis,12");
    insert_row(bm, last, "3,Maria,20");

    ScanOperator scan(dm, bm);
    SelectOperator select(&scan, [](const std::string& row) {
        return std::stoi(csv_split(row)[2]) >= 15;
    });
    ProjectOperator project(&select, {1, 2});

    project.open();
    std::string row;
    assert(project.next(row)); assert(row == "Ana,18");
    assert(project.next(row)); assert(row == "Maria,20");
    assert(!project.next(row));
    project.close();

    std::cout << "[OK] pipeline Scan->Select->Project correcto\n\n";
}

// ── test_nested_loop_join ────────────────────────────────────────────
void test_nested_loop_join() {
    std::cout << "=== test_nested_loop_join ===\n";
    DiskManager dm_est("data/q_join_est.db");
    BufferManager bm_est(dm_est, 10);
    PageId last_est = INVALID_PAGE;
    insert_row(bm_est, last_est, "1,Ana");
    insert_row(bm_est, last_est, "2,Luis");

    DiskManager dm_cur("data/q_join_cur.db");
    BufferManager bm_cur(dm_cur, 10);
    PageId last_cur = INVALID_PAGE;
    insert_row(bm_cur, last_cur, "1,BDII");
    insert_row(bm_cur, last_cur, "1,SO");
    insert_row(bm_cur, last_cur, "2,Redes");

    ScanOperator scan_est(dm_est, bm_est);
    ScanOperator scan_cur(dm_cur, bm_cur);

    NestedLoopJoinOperator join(&scan_est, &scan_cur, [](const std::string& l, const std::string& r) {
        return csv_split(l)[0] == csv_split(r)[0]; // estudiante.id = curso.id_estudiante
    });

    join.open();
    std::string row;
    int count = 0;
    while (join.next(row)) {
        std::cout << "  " << row << "\n";
        count++;
    }
    join.close();

    assert(count == 3); // Ana x2 cursos, Luis x1
    std::cout << "[OK] nested loop join devolvió 3 combinaciones\n\n";
}

// ── test_index_nested_loop_join ─────────────────────────────────────
void test_index_nested_loop_join() {
    std::cout << "=== test_index_nested_loop_join ===\n";
    DiskManager dm_est("data/q_idx_est.db");
    BufferManager bm_est(dm_est, 10);
    PageId last_est = INVALID_PAGE;
    insert_row(bm_est, last_est, "1,Ana");
    insert_row(bm_est, last_est, "2,Luis");

    DiskManager dm_bec("data/q_idx_bec.db");
    BufferManager bm_bec(dm_bec, 10);
    PageId last_bec = INVALID_PAGE;
    RID rid1 = insert_row(bm_bec, last_bec, "1,500");
    RID rid2 = insert_row(bm_bec, last_bec, "2,300");

    // Índice B+Tree: id_estudiante -> RID en la tabla de becas
    BTree index(bm_bec);
    index.insert(1, rid1);
    index.insert(2, rid2);

    ScanOperator scan_est(dm_est, bm_est);
    IndexNestedLoopJoinOperator ijoin(&scan_est, bm_bec, index, [](const std::string& l) {
        return std::stoi(csv_split(l)[0]);
    });

    ijoin.open();
    std::string row;
    int count = 0;
    while (ijoin.next(row)) {
        std::cout << "  " << row << "\n";
        count++;
    }
    ijoin.close();

    assert(count == 2);
    std::cout << "[OK] index nested loop join encontró ambas becas vía B+Tree\n\n";
}

// ── test_performance_hit_rate ───────────────────────────────────────
// Inserta muchas filas, escanea varias veces y mide hit rate + tiempo.
void test_performance_hit_rate() {
    std::cout << "=== test_performance_hit_rate ===\n";
    DiskManager dm("data/q_perf.db");
    BufferManager bm(dm, 20); // buffer chico a propósito para forzar misses
    PageId last = INVALID_PAGE;

    const int N = 500;
    for (int i = 0; i < N; i++) {
        insert_row(bm, last, std::to_string(i) + ",fila" + std::to_string(i) + "," + std::to_string(i % 21));
    }
    std::cout << "Filas insertadas   : " << N << "\n";
    std::cout << "Páginas usadas      : " << dm.get_num_pages() << "\n";
    std::cout << "Hit rate tras carga : " << bm.hit_rate() << "%\n";

    // Repetir el mismo scan varias veces para ver cómo mejora el hit rate
    auto t0 = std::chrono::high_resolution_clock::now();
    int total_rows = 0;
    for (int pass = 0; pass < 3; pass++) {
        ScanOperator scan(dm, bm);
        SelectOperator select(&scan, [](const std::string& row) {
            return std::stoi(csv_split(row)[2]) >= 15;
        });
        select.open();
        std::string row;
        while (select.next(row)) total_rows++;
        select.close();
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    std::cout << "Filas que pasaron el filtro (3 pasadas) : " << total_rows << "\n";
    std::cout << "Tiempo total (3 scans + select)         : " << ms << " ms\n";
    std::cout << "Hit rate final                          : " << bm.hit_rate() << "%\n";
    std::cout << "Total requests / hits                   : "
              << bm.get_total_requests() << " / " << bm.get_cache_hits() << "\n";

    int expected_per_pass = 0;
    for (int i = 0; i < N; i++) if (i % 21 >= 15) expected_per_pass++;
    assert(total_rows == 3 * expected_per_pass);
    std::cout << "[OK] rendimiento medido, resultados consistentes\n\n";
}

int main() {
    system("mkdir -p data");
    test_scan();
    test_select();
    test_project();
    test_pipeline();
    test_nested_loop_join();
    test_index_nested_loop_join();
    test_performance_hit_rate();
    std::cout << "=== Todas las pruebas del motor de consultas pasaron ===\n";
    return 0;
}
