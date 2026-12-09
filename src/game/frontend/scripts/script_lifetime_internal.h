#pragma once

#include "game/frontend/scripts/fescript.h"

namespace nfs::frontend {
// These are the original two copy-constructor argument words. The first is
// reused for a borrowed holder; the second becomes the fieldwise loop index.
struct __attribute__((may_alias)) ScriptCopyPacket {
    volatile unsigned sourceOrHolder;
    volatile unsigned fieldwiseOrIndex;
};
static_assert(sizeof(ScriptCopyPacket) == 8);

namespace script_lifetime {
template <class T>
struct __attribute__((may_alias)) Cell {
    T value;
};

template <class T>
volatile T& At(void* base, unsigned offset) {
    return reinterpret_cast<volatile Cell<T>*>(
        reinterpret_cast<unsigned>(base) + offset)->value;
}
inline void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}

// Native state 1 releases the embedded events, state 0 resets the base table.
struct Credits {
    FEScript* script;
    int stage = -1;
};
void ReleaseCredits(void* payload);
void InitializePrefix(FEScript* script);
void InitializeTail(FEScript* script);
void CopyEvents(FEScript* destination, FEScript* source);
}  // namespace script_lifetime
}  // namespace nfs::frontend
