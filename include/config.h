#ifndef CONFIG_H
#define CONFIG_H

#include <string>

namespace config {
    inline bool verbose = true;
    inline bool debug = false;

    inline unsigned int transposition_table_size = 1024; // in MB
    constexpr unsigned int PAWN_HASH_TABLE_SIZE = 32768; // 2^15
    constexpr int RFP_MARGIN_BASE = 120;
    constexpr int CHECK_TIME_AFTER_NODES = 2048;

    constexpr auto author = "Tomasz Cach";
    constexpr auto name = "Chess Engine v1.0";
}

#endif // CONFIG_H
