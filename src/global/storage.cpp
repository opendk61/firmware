#include "storage.h"
#include <string.h>
#include "hardware/flash.h"
#include "hardware/sync.h"

namespace storage {

// A flash sector of its own for each block, from 960 KB on, far behind the program.
constexpr uint32_t OFFSET = 960 * 1024;
// Change this number when something that is already stored changes its place. New values at the end are fine.
constexpr uint32_t MAGIC = 0x384B4443;
static_assert(OFFSET + BLOCKS * FLASH_SECTOR_SIZE <= PICO_FLASH_SIZE_BYTES);

static uint32_t offset_of(int block) { return OFFSET + block * FLASH_SECTOR_SIZE; }
static const uint8_t *stored_in(int block) { return reinterpret_cast<const uint8_t *>(XIP_BASE + offset_of(block)); }

static uint32_t checksum(const uint8_t *data, unsigned size) {
    uint32_t h = 2166136261u;  // FNV-1a
    for (unsigned i = 0; i < size; i++) h = (h ^ data[i]) * 16777619u;
    return h;
}

struct Header {
    uint32_t magic, size, checksum;
};

// Layout: header, data
bool load(int block, void *data, unsigned size) {
    const uint8_t *stored = stored_in(block);
    Header header;
    memcpy(&header, stored, sizeof header);
    const uint8_t *stored_data = stored + sizeof header;
    if (header.magic != MAGIC || header.size > FLASH_PAGE_SIZE - sizeof header) return false;
    if (header.checksum != checksum(stored_data, header.size)) return false;
    memcpy(data, stored_data, header.size < size ? header.size : size);
    return true;
}

void save(int block, const void *data, unsigned size) {
    static uint8_t page[FLASH_PAGE_SIZE];
    Header header = {MAGIC, size, checksum(static_cast<const uint8_t *>(data), size)};
    if (size + sizeof header > sizeof page) return;
    memset(page, 0xFF, sizeof page);
    memcpy(page, &header, sizeof header);
    memcpy(page + sizeof header, data, size);
    if (!memcmp(page, stored_in(block), size + sizeof header)) return;  // unchanged
    // Nothing may read the flash meanwhile. The program runs in RAM (see CMakeLists.txt), so the other core can go on.
    uint32_t irq = save_and_disable_interrupts();
    flash_range_erase(offset_of(block), FLASH_SECTOR_SIZE);
    flash_range_program(offset_of(block), page, sizeof page);
    restore_interrupts(irq);
}

}  // namespace storage
