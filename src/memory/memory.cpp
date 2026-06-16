#include "memory/memory.hpp"

#include <stdexcept>

namespace nanocore {

Memory::Memory(uint32_t size_bytes) : data_(size_bytes, 0) {}

void Memory::check(uint32_t addr, uint32_t n) const {
    if (static_cast<uint64_t>(addr) + n > data_.size()) {
        throw std::out_of_range("memory access out of range");
    }
}

uint8_t Memory::read8(uint32_t addr) const {
    check(addr, 1);
    return data_[addr];
}

uint16_t Memory::read16(uint32_t addr) const {
    check(addr, 2);
    return static_cast<uint16_t>(data_[addr] | (data_[addr + 1] << 8));
}

uint32_t Memory::read32(uint32_t addr) const {
    check(addr, 4);
    return static_cast<uint32_t>(data_[addr]) |
           (static_cast<uint32_t>(data_[addr + 1]) << 8) |
           (static_cast<uint32_t>(data_[addr + 2]) << 16) |
           (static_cast<uint32_t>(data_[addr + 3]) << 24);
}

void Memory::write8(uint32_t addr, uint8_t value) {
    check(addr, 1);
    data_[addr] = value;
}

void Memory::write16(uint32_t addr, uint16_t value) {
    check(addr, 2);
    data_[addr] = static_cast<uint8_t>(value & 0xFF);
    data_[addr + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
}

void Memory::write32(uint32_t addr, uint32_t value) {
    check(addr, 4);
    data_[addr] = static_cast<uint8_t>(value & 0xFF);
    data_[addr + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
    data_[addr + 2] = static_cast<uint8_t>((value >> 16) & 0xFF);
    data_[addr + 3] = static_cast<uint8_t>((value >> 24) & 0xFF);
}

void Memory::load(uint32_t addr, const std::vector<uint8_t>& bytes) {
    check(addr, static_cast<uint32_t>(bytes.size()));
    for (size_t i = 0; i < bytes.size(); ++i) {
        data_[addr + i] = bytes[i];
    }
}

}  // namespace nanocore
