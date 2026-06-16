// Configurable set-associative cache model (memory-hierarchy statistics).
//
// Direct-mapped is the special case ways == 1. The cache models tags, validity,
// LRU replacement and write-back/write-allocate so it reports realistic
// hit/miss/eviction/write-back counts for an access stream. The actual data
// bytes live in Memory; this model accounts for the hierarchy.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nanocore {

struct CacheStats {
    uint64_t accesses = 0;
    uint64_t hits = 0;
    uint64_t misses = 0;
    uint64_t reads = 0;
    uint64_t writes = 0;
    uint64_t writebacks = 0;
    uint64_t evictions = 0;

    double hit_rate() const {
        return accesses ? static_cast<double>(hits) / static_cast<double>(accesses) : 0.0;
    }
    double miss_rate() const {
        return accesses ? static_cast<double>(misses) / static_cast<double>(accesses) : 0.0;
    }
};

class Cache {
public:
    // num_sets and block_size must be powers of two; ways >= 1.
    Cache(uint32_t num_sets, uint32_t ways, uint32_t block_size);

    // Account one access; returns true on a hit. Write-allocate on a miss.
    bool access(uint32_t addr, bool is_write);

    const CacheStats& stats() const { return stats_; }
    void reset();

    std::string config() const;
    uint32_t num_sets() const { return num_sets_; }
    uint32_t ways() const { return ways_; }
    uint32_t block_size() const { return block_size_; }

private:
    struct Line {
        bool valid = false;
        bool dirty = false;
        uint32_t tag = 0;
        uint64_t last_used = 0;
    };

    uint32_t num_sets_;
    uint32_t ways_;
    uint32_t block_size_;
    uint32_t set_shift_;
    uint32_t set_mask_;
    uint32_t tag_shift_;
    uint64_t clock_ = 0;
    std::vector<Line> lines_;  // num_sets_ * ways_, row-major by set
    CacheStats stats_;
};

}  // namespace nanocore
