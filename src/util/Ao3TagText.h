#pragma once

#include <cstdint>
#include <vector>

#include "Ao3Search.h"

// One streaming pass over /.crosspoint/ao3_tag_text.tsv.
// A missing file is not an error: both vectors come back empty.
// The file is never written here, so a longer record from the PC indexer is left as it is.
//
// hashes and masks are parallel, sorted by hash. Bit i of a mask is set when
// filters[i] matched that line. Only All and Tags scopes are tested.
namespace ao3tags {

void collect(const std::vector<SearchFilter>& filters, std::vector<uint32_t>& hashes,
             std::vector<uint32_t>& masks);

}  // namespace ao3tags
