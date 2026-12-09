#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL PopSlot_5b0d20(void* self);
}  // namespace nfs::frontend



// cFEng, zFe.obj: more of the relays that hand a call to the FEngine held
// at [this]. Each is
// `mov ecx,[ecx]` and a tail jump; nothing in the image references them.
// The stack passes through untouched, so each takes as many words as its
// target's `ret` takes off, and answers whatever eax the target leaves.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BE800 (FEngine::Render): thiscall, bare `ret`.
using Render516a30Fn = unsigned NFS_THISCALL(void* engine);

// 0x00516A30, 7 bytes. Relay to 0x005BE800 on [this]. Thiscall, `ret`.
unsigned NFS_THISCALL Render_516a30(void* self) {
    return ::nfs::CodeAt<Render516a30Fn>(0x005be800u)(At<void*>(self, 0x0));
}

// 0x005B7BB0: thiscall, `ret 0x4`; answers in al (0 when the stack of
// sixteen markers is full, 1 otherwise), the rest of eax passes through.
using Marker516a40Fn = unsigned NFS_THISCALL(void* engine, const char* name);

// 0x00516A40, 7 bytes. Relay to 0x005B7BB0 on [this]. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL PushMarker_516a40(void* self, const char* name) {
    return ::nfs::CodeAt<Marker516a40Fn>(0x005b7bb0u)(At<void*>(self, 0x0),
                                                      name);
}

// 0x005B0D20: thiscall, bare `ret`; answers a pointer (or zero).
using PopMarker516a60Fn = void* NFS_THISCALL(void* engine);

// 0x00516A60, 7 bytes. Relay to 0x005B0D20 on [this]. Thiscall, `ret`.
void* NFS_THISCALL PopMarker_516a60(void* self) {
    return ::nfs::Named<PopMarker516a60Fn>(&::nfs::frontend::PopSlot_5b0d20)(
        At<void*>(self, 0x0));
}

// 0x005B7580 (FEngine::FindIdlePackage): thiscall, `ret 0x4`, answers the
// node 0x005B5B10 found.
using Find516ae0Fn = void* NFS_THISCALL(void* engine, unsigned key);

// 0x00516AE0, 7 bytes. Relay to 0x005B7580 on [this]. Thiscall, `ret 0x4`.
void* NFS_THISCALL FindIdle_516ae0(void* self, unsigned key) {
    return ::nfs::CodeAt<Find516ae0Fn>(0x005b7580u)(At<void*>(self, 0x0),
                                                    key);
}

// 0x005B07F0: two stack words and `ret 0x8`; it never reads ecx, but the
// relay loads it all the same, so it is called here as a thiscall (both
// take the same eight bytes off). The second word is stored as a byte.
using Flag516d30Fn = void NFS_THISCALL(void* engine, void* object,
                                       unsigned flag);

// 0x00516D30, 7 bytes. Relay to 0x005B07F0 with [this] in ecx. Thiscall,
// `ret 0x8`.
void NFS_THISCALL SetFlag_516d30(void* self, void* object, unsigned flag) {
    ::nfs::CodeAt<Flag516d30Fn>(0x005b07f0u)(At<void*>(self, 0x0), object,
                                             flag);
}

// 0x005BE6A0 (FEngine::UnloadPackage): thiscall, `ret 0x4`, answers in AL.
using Unload564ac0Fn = int NFS_THISCALL(void* engine, void* package);

// 0x00564AC0, 7 bytes. Relay to 0x005BE6A0 on [this]. Thiscall, `ret 0x4`.
int NFS_THISCALL Unload_564ac0(void* self, void* package) {
    return ::nfs::CodeAt<Unload564ac0Fn>(0x005be6a0u)(At<void*>(self, 0x0),
                                                      package);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00516a30, nfs::frontend::Render_516a30);
NFS_DIAGNOSTIC_CODE(0x00516a30, nfs::frontend::Render_516a30);
NFS_BIND_CODE(0x00516a40, nfs::frontend::PushMarker_516a40);
NFS_DIAGNOSTIC_CODE(0x00516a40, nfs::frontend::PushMarker_516a40);
NFS_BIND_CODE(0x00516a60, nfs::frontend::PopMarker_516a60);
NFS_DIAGNOSTIC_CODE(0x00516a60, nfs::frontend::PopMarker_516a60);
NFS_BIND_CODE(0x00516ae0, nfs::frontend::FindIdle_516ae0);
NFS_DIAGNOSTIC_CODE(0x00516ae0, nfs::frontend::FindIdle_516ae0);
NFS_BIND_CODE(0x00516d30, nfs::frontend::SetFlag_516d30);
NFS_DIAGNOSTIC_CODE(0x00516d30, nfs::frontend::SetFlag_516d30);
NFS_BIND_CODE(0x00564ac0, nfs::frontend::Unload_564ac0);
NFS_DIAGNOSTIC_CODE(0x00564ac0, nfs::frontend::Unload_564ac0);
