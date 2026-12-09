#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::copy {
using DefaultAttributeValueStorage = std::byte[0x800];
extern DefaultAttributeValueStorage defaultAttributeValueStorage __asm__("defaultAttributeValueStorage");
namespace raw {
extern unsigned char defaultAttributeValueStorage[] __asm__("defaultAttributeValueStorage");
}
namespace at {
inline constexpr unsigned defaultAttributeValueStorage = 0x009205e0u;
}
}  // namespace nfs::copy

namespace nfs::attrib {

// What a lookup returns when the attribute is not there: a block of zeros
// that nothing ever writes to, so every absent attribute reads as zero.
//
// Inlined lookups and the out-of-line fallback all return the same buffer.
#if defined(__x86_64__)
inline void* const kDefaultValue = ::nfs::copy::defaultAttributeValueStorage;
#else
inline void* const kDefaultValue = reinterpret_cast<void*>(NFS_AT_INT(defaultAttributeValueStorage));
#endif

// The size is ignored — the original takes it and never looks at it, because
// one buffer of zeros serves every type. It stays in the signature because the
// call sites push it and the stack has to balance.
void* DefaultValuePtr(unsigned size);

}  // namespace nfs::attrib
