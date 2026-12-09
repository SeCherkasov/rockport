#pragma once
#include <cstddef>

namespace nfs::net {
// 0x0078FDD0 passes this parser to 0x00835B40/0x00835CA0/0x00835A90;
// those bodies dereference its depth, stack and transport fields.
struct DocumentParserRuntimePrefix;
struct DocumentParserSlot { DocumentParserRuntimePrefix* field_00; };
static_assert(sizeof(DocumentParserSlot::field_00) == 4);
}  // namespace nfs::net
