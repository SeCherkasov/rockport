#include "core/hook.h"
#include "core/original.h"

// Field setter for the voice engine built by CreateEngine (0x00864960).

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00865000, 17 bytes. Stores `value` in the engine's +0x18 when it
// differs from what is there (the compare comes first, as in the
// original). Two stack words -- the engine at [esp+0x4], the value at
// [esp+0x8] -- and a bare `ret`: cdecl.
void SetField18_865000(void* engine, int value) {
    int& field = At<int>(engine, 0x18);
    if (field != value) {
        field = value;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00865000, nfs::net::SetField18_865000);
NFS_DIAGNOSTIC_CODE(0x00865000, nfs::net::SetField18_865000);
