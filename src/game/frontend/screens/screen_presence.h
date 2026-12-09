#pragma once

#include "core/original.h"

namespace nfs::frontend {
// Semantic presence query; callers consume only its bool value.
bool NFS_THISCALL NameExists_516b50(void* registry, const char* name);

// Native 0x516B50 word: lookup upper bits and its SETNE AL result.
unsigned NFS_THISCALL ReadScreenPresenceWord(void* registry, const char* name)
    __attribute__((force_align_arg_pointer));
}  // namespace nfs::frontend
