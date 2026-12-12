#include "Ao3TagText.h"

#include <HalStorage.h>
#include <LibraryText.h>

#include <algorithm>
#include <cstring>

namespace ao3tags {
namespace {

constexpr const char* kPath = "/.crosspoint/ao3_tag_text.tsv";
constexpr size_t kFoldCap = 800;

uint32_t relevantBits(const std::vector<SearchFilter>& filters) {
  uint32_t bits = 0;
  const size_t n = std::min(filters.size(), static_cast<size_t>(32));
  for (size_t i = 0; i < n; i++) {
    if (!filters[i].active()) continue;
    if (filters[i].fields == SEARCH_ALL || filters[i].fields == SEARCH_TAGS) bits |= (1u << i);
  }
  return bits;
}

bool parseHash(const char* line, uint32_t& hash, const char*& rest) {
  hash = 0;
  for (int i = 0; i < 8; i++) {
    const char c = line[i];
    uint32_t nibble;
    if (c >= '0' && c <= '9') nibble = static_cast<uint32_t>(c - '0');
    else if (c >= 'a' && c <= 'f') nibble = static_cast<uint32_t>(c - 'a' + 10);
    else if (c >= 'A' && c <= 'F') nibble = static_cast<uint32_t>(c - 'A' + 10);
    else return false;
    hash = (hash << 4) | nibble;
  }
  if (line[8] != '\t') return false;
  rest = line + 9;
  return true;
}

}  // namespace

void collect(const std::vector<SearchFilter>& filters, std::vector<uint32_t>& hashes,
             std::vector<uint32_t>& masks) {
  hashes.clear();
  masks.clear();
  const uint32_t wanted = relevantBits(filters);
  if (wanted == 0 || !Storage.exists(kPath)) return;

  HalFile f;
  if (!Storage.openFileForRead("AO3T", kPath, f)) return;

  std::string line;
  line.reserve(256);
  char chunk[512];
  int got;
  auto finishLine = [&]() {
    if (line.empty()) return;
    uint32_t hash = 0;
    const char* rest = nullptr;
    if (!parseHash(line.c_str(), hash, rest) || rest == nullptr || rest[0] == '\0') {
      line.clear();
      return;
    }
    const std::string folded = library::fold(std::string(rest, strnlen(rest, kFoldCap)));
    uint32_t mask = 0;
    const size_t n = std::min(filters.size(), static_cast<size_t>(32));
    for (size_t i = 0; i < n; i++) {
      if ((wanted & (1u << i)) == 0) continue;
      if (library::matchesQuery(folded, filters[i].needle)) mask |= (1u << i);
    }
    if (mask != 0) {
      hashes.push_back(hash);
      masks.push_back(mask);
    }
    line.clear();
  };

  while ((got = f.read(reinterpret_cast<uint8_t*>(chunk), sizeof(chunk))) > 0) {
    for (int i = 0; i < got; i++) {
      const char c = chunk[i];
      if (c == '\n') finishLine();
      else if (c != '\r' && line.size() < 1200) line.push_back(c);
    }
  }
  finishLine();
  f.close();

  std::vector<size_t> order(hashes.size());
  for (size_t i = 0; i < order.size(); i++) order[i] = i;
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return hashes[a] < hashes[b]; });
  std::vector<uint32_t> sortedHashes;
  std::vector<uint32_t> sortedMasks;
  sortedHashes.reserve(hashes.size());
  sortedMasks.reserve(masks.size());
  for (size_t i : order) {
    if (!sortedHashes.empty() && sortedHashes.back() == hashes[i]) {
      sortedMasks.back() |= masks[i];
    } else {
      sortedHashes.push_back(hashes[i]);
      sortedMasks.push_back(masks[i]);
    }
  }
  hashes.swap(sortedHashes);
  masks.swap(sortedMasks);
}

}  // namespace ao3tags
