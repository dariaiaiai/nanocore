#include "memory/cache.hpp"

#include <stdexcept>

namespace nanocore {

static uint32_t log2_pow2(uint32_t v) {
    uint32_t n = 0;
    while (v > 1) {
        v >>= 1;
        ++n;
    }
    return n;
}

static bool is_pow2(uint32_t v) { return v != 0 && (v & (v - 1)) == 0; }

Cache::Cache(uint32_t num_sets, uint32_t ways, uint32_t block_size)
    : num_sets_(num_sets), ways_(ways), block_size_(block_size) {
    if (!is_pow2(num_sets) || !is_pow2(block_size) || ways == 0) {
        throw std::invalid_argument("cache geometry must use powers of two");
    }
    set_shift_ = log2_pow2(block_size_);
    set_mask_ = num_sets_ - 1;
    tag_shift_ = set_shift_ + log2_pow2(num_sets_);
    lines_.assign(static_cast<size_t>(num_sets_) * ways_, Line{});
}

void Cache::reset() {
    for (auto& l : lines_) {
        l = Line{};
    }
    stats_ = CacheStats{};
    clock_ = 0;
}

bool Cache::access(uint32_t addr, bool is_write) {
    ++clock_;
    ++stats_.accesses;
    if (is_write) {
        ++stats_.writes;
    } else {
        ++stats_.reads;
    }

    const uint32_t set = (addr >> set_shift_) & set_mask_;
    const uint32_t tag = addr >> tag_shift_;
    Line* base = &lines_[static_cast<size_t>(set) * ways_];

    // Probe the set for a matching valid line.
    for (uint32_t w = 0; w < ways_; ++w) {
        Line& line = base[w];
        if (line.valid && line.tag == tag) {
            line.last_used = clock_;
            if (is_write) {
                line.dirty = true;
            }
            ++stats_.hits;
            return true;
        }
    }

    // Miss: choose a victim (first invalid, else least-recently-used).
    ++stats_.misses;
    Line* victim = nullptr;
    for (uint32_t w = 0; w < ways_; ++w) {
        if (!base[w].valid) {
            victim = &base[w];
            break;
        }
    }
    if (victim == nullptr) {
        victim = &base[0];
        for (uint32_t w = 1; w < ways_; ++w) {
            if (base[w].last_used < victim->last_used) {
                victim = &base[w];
            }
        }
        ++stats_.evictions;
        if (victim->dirty) {
            ++stats_.writebacks;
        }
    }

    // Write-allocate: bring the block in.
    victim->valid = true;
    victim->tag = tag;
    victim->dirty = is_write;
    victim->last_used = clock_;
    return false;
}

std::string Cache::config() const {
    return std::to_string(num_sets_) + " sets x " + std::to_string(ways_) +
           "-way x " + std::to_string(block_size_) + "B blocks";
}

}  // namespace nanocore
