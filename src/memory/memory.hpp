// Flat little-endian byte-addressable memory.
#pragma once

#include <cstdint>
#include <vector>

namespace nanocore {

class Memory {
public:
    explicit Memory(uint32_t size_bytes = 1u << 20);  // default 1 MiB

    uint8_t read8(uint32_t addr) const;
    uint16_t read16(uint32_t addr) const;
    uint32_t read32(uint32_t addr) const;

    void write8(uint32_t addr, uint8_t value);
    void write16(uint32_t addr, uint16_t value);
    void write32(uint32_t addr, uint32_t value);

    // Bulk-load a byte image at addr (e.g. an assembled program).
    void load(uint32_t addr, const std::vector<uint8_t>& bytes);

    uint32_t size() const { return static_cast<uint32_t>(data_.size()); }

private:
    void check(uint32_t addr, uint32_t n) const;
    std::vector<uint8_t> data_;
};

}  // namespace nanocore
