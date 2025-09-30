#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <sstream>

#ifdef USE_SQLITE
#include <sqlite3.h>
#endif

#include "genome.h"

class DB {
public:
#ifdef USE_SQLITE
    sqlite3* conn = nullptr;
#endif
    bool open(const std::string& path) {
#ifdef USE_SQLITE
        if (sqlite3_open(path.c_str(), &conn) != SQLITE_OK) {
            std::cerr << "sqlite3_open error" << std::endl; return false;
        }
        return true;
#else
        (void)path; return false;
#endif
    }

    void initSchema() {
#ifdef USE_SQLITE
        const char* sql =
            "CREATE TABLE IF NOT EXISTS species (id INTEGER PRIMARY KEY, name TEXT, genome_hex TEXT, created_at TEXT);"
            "CREATE TABLE IF NOT EXISTS individuals (id INTEGER PRIMARY KEY, species_id INTEGER, parent_id INTEGER, genome_hex TEXT, birth_time INTEGER, death_time INTEGER, birth_energy REAL, final_energy REAL);";
        char* err = nullptr;
        if (sqlite3_exec(conn, sql, 0, 0, &err) != SQLITE_OK) {
            std::cerr << "DB init error: " << (err?err:"?") << std::endl;
            if (err) sqlite3_free(err);
        }
#endif
    }

    int saveSpecies(const std::string& name, const Genome& g) {
#ifdef USE_SQLITE
        const char* sql = "INSERT INTO species (name, genome_hex, created_at) VALUES (?1, ?2, datetime('now'))";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(conn, sql, -1, &stmt, nullptr) != SQLITE_OK) return -1;
        sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_STATIC);
        std::string hex = g.hexDump();
        sqlite3_bind_text(stmt, 2, hex.c_str(), -1, SQLITE_STATIC);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE) return -1;
        return (int)sqlite3_last_insert_rowid(conn);
#else
        (void)name; (void)g; return -1;
#endif
    }

    std::vector<std::pair<int,std::string>> listSpecies() {
        std::vector<std::pair<int,std::string>> out;
#ifdef USE_SQLITE
        const char* sql = "SELECT id, name FROM species ORDER BY id DESC";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(conn, sql, -1, &stmt, nullptr) != SQLITE_OK) return out;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int id = sqlite3_column_int(stmt, 0);
            const unsigned char* txt = sqlite3_column_text(stmt, 1);
            out.emplace_back(id, txt ? (const char*)txt : "");
        }
        sqlite3_finalize(stmt);
#endif
        return out;
    }

    bool loadSpeciesGenome(int id, Genome &g) {
#ifdef USE_SQLITE
        const char* sql = "SELECT genome_hex FROM species WHERE id = ?1 LIMIT 1";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(conn, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
        sqlite3_bind_int(stmt, 1, id);
        bool ok = false;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char* txt = sqlite3_column_text(stmt, 0);
            if (txt) {
                std::string hex((const char*)txt);
                // convert hex to bytes
                g.data.clear(); g.data.resize(hex.size()/2);
                for (size_t i=0;i<hex.size();i+=2) {
                    unsigned int byte; std::stringstream ss; ss << std::hex << hex.substr(i,2); ss >> byte;
                    g.data[i/2] = (uint8_t)byte;
                }
                ok = true;
            }
        }
        sqlite3_finalize(stmt);
        return ok;
#else
        (void)id; (void)g; return false;
#endif
    }
};