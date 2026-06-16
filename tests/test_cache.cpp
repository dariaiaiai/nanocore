#include <gtest/gtest.h>

#include "memory/cache.hpp"

using namespace nanocore;

TEST(Cache, SequentialWithinBlockHitsAfterCompulsoryMiss) {
    // 16 B block = 4 words; the first word misses, the rest of the block hits.
    Cache c(4, 1, 16);
    EXPECT_FALSE(c.access(0x00, false));  // compulsory miss
    EXPECT_TRUE(c.access(0x04, false));   // same block -> hit
    EXPECT_TRUE(c.access(0x08, false));
    EXPECT_TRUE(c.access(0x0C, false));
    EXPECT_EQ(c.stats().accesses, 4u);
    EXPECT_EQ(c.stats().misses, 1u);
    EXPECT_EQ(c.stats().hits, 3u);
    EXPECT_DOUBLE_EQ(c.stats().hit_rate(), 0.75);
}

TEST(Cache, DirectMappedConflictThrashes) {
    // 0x000 and 0x100 map to the same set in a 4-set/16B direct-mapped cache.
    Cache c(4, 1, 16);
    EXPECT_FALSE(c.access(0x000, false));  // miss, fills empty line
    EXPECT_FALSE(c.access(0x100, false));  // miss, evicts 0x000
    EXPECT_FALSE(c.access(0x000, false));  // miss again, evicts 0x100
    EXPECT_EQ(c.stats().misses, 3u);
    EXPECT_EQ(c.stats().hits, 0u);
    EXPECT_EQ(c.stats().evictions, 2u);
}

TEST(Cache, TwoWayLruEviction) {
    // All three addresses map to set 0; LRU must evict the least-recently used.
    Cache c(2, 2, 16);
    EXPECT_FALSE(c.access(0x000, false));  // miss -> way fill (A)
    EXPECT_FALSE(c.access(0x100, false));  // miss -> way fill (B); set full
    EXPECT_TRUE(c.access(0x000, false));   // hit A (A now MRU)
    EXPECT_FALSE(c.access(0x200, false));  // miss -> evict LRU (B)
    EXPECT_FALSE(c.access(0x100, false));  // miss -> B was evicted; evict LRU (A)
    EXPECT_EQ(c.stats().hits, 1u);
    EXPECT_EQ(c.stats().misses, 4u);
    EXPECT_EQ(c.stats().evictions, 2u);
}

TEST(Cache, WriteBackOnDirtyEviction) {
    Cache c(2, 1, 16);
    EXPECT_FALSE(c.access(0x00, true));    // write miss -> line dirty
    EXPECT_FALSE(c.access(0x100, false));  // same set -> evict the dirty line
    EXPECT_EQ(c.stats().evictions, 1u);
    EXPECT_EQ(c.stats().writebacks, 1u);
    EXPECT_EQ(c.stats().writes, 1u);
    EXPECT_EQ(c.stats().reads, 1u);
}

TEST(Cache, WriteThenReadSameAddressHits) {
    Cache c(8, 2, 16);
    EXPECT_FALSE(c.access(0x40, true));  // write-allocate brings the block in
    EXPECT_TRUE(c.access(0x40, false));  // subsequent read hits
}

TEST(Cache, ConfigStringAndGeometry) {
    Cache c(16, 4, 32);
    EXPECT_EQ(c.num_sets(), 16u);
    EXPECT_EQ(c.ways(), 4u);
    EXPECT_EQ(c.block_size(), 32u);
    EXPECT_NE(c.config().find("4-way"), std::string::npos);
}

TEST(Cache, RejectsNonPowerOfTwoGeometry) {
    EXPECT_THROW(Cache(3, 1, 16), std::invalid_argument);
    EXPECT_THROW(Cache(4, 1, 10), std::invalid_argument);
}
