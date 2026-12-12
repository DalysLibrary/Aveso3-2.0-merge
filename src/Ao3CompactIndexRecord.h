#pragma once
#include <stdint.h>

#pragma pack(push, 1)
struct CompactIndexRecord {
    char     title[64];         // truncated title
    char     author[32];        // truncated author
    uint32_t wordCount;         // from scraping
    uint32_t addedSequence;     // monotonically increasing counter assigned at index write time
    char     seriesName[32];    // from scraping
    uint16_t seriesPart;        // position within series, 0 if none
    char     fandom[32];        // scraped from epub HTML
    char     relationship1[32]; // primary pairing — scraped from epub HTML
    char     relationship2[32]; // secondary pairing — scraped from epub HTML
    uint32_t cacheHash;         // uint32_t cast of std::hash<std::string>{}(epubPath)
    uint8_t  flags;             // bitmask: see AO3_FLAG_* constants below
};
#pragma pack(pop)

// Exactly 239 bytes on disk
static_assert(sizeof(CompactIndexRecord) == 239, "CompactIndexRecord must be exactly 239 bytes");

constexpr uint8_t AO3_FLAG_TOMBSTONE = 0x01;  // bit 0: deleted
constexpr uint8_t AO3_FLAG_FINISHED  = 0x02;  // bit 1: marked finished by user
constexpr uint8_t AO3_FLAG_EXPLICIT  = 0x04;  // bit 2: rating == 'E'
constexpr uint8_t AO3_FLAG_COMPLETED = 0x08;  // bit 3: work is complete
constexpr uint8_t AO3_FLAG_ONESHOT   = 0x10;  // bit 4: complete && chapterCount == 1
constexpr uint8_t AO3_FLAG_HAS_META  = 0x20;  // bit 5: bits 2..4 populated
// Bits 6 and 7 are the reader's status. Official bits 0-5 are unchanged.
// 0 = unread, 1 = reading, 2 = finished. Bit 1 stays in step with finished.
constexpr uint8_t AO3_READ_STATUS_SHIFT = 6;
constexpr uint8_t AO3_READ_STATUS_MASK  = 0xC0;

inline uint8_t ao3ReadStatus(uint8_t flags) {
  return static_cast<uint8_t>((flags & AO3_READ_STATUS_MASK) >> AO3_READ_STATUS_SHIFT);
}

// A record written before bits 6-7 existed still has Finished on bit 1.
inline uint8_t ao3EffectiveReadStatus(uint8_t flags) {
  const uint8_t status = ao3ReadStatus(flags);
  if (status == 0 && (flags & AO3_FLAG_FINISHED)) return 2;
  return status > 2 ? 0 : status;
}

inline uint8_t ao3WithReadStatus(uint8_t flags, uint8_t status) {
  flags = static_cast<uint8_t>((flags & ~AO3_READ_STATUS_MASK) |
                               ((status & 0x03) << AO3_READ_STATUS_SHIFT));
  if (status == 2) flags = static_cast<uint8_t>(flags | AO3_FLAG_FINISHED);
  else flags = static_cast<uint8_t>(flags & ~AO3_FLAG_FINISHED);
  return flags;
}

// 2500 only on PSRAM boards. Everyone else keeps the official 1000.
#if defined(BOARD_HAS_PSRAM)
constexpr uint16_t MAX_LIBRARY_BOOKS = 2500;
#else
constexpr uint16_t MAX_LIBRARY_BOOKS = 1000;
#endif
constexpr uint32_t INDEX_HEADER_SIZE = 12;

inline uint32_t offsetOf(uint16_t i) {
    return INDEX_HEADER_SIZE + i * (uint32_t)sizeof(CompactIndexRecord);
}
