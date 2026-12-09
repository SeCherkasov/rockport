#include "core/hook.h"
#include "platform/debug_break.h"
#include "core/original.h"

// 0x0066F240 and fifteen copies: the checked cast the parameter blocks use.
// The class names itself through its own TypeName, the object is asked for the
// word at +0x04 and for the name at +0x00, and only when both agree is the
// object accepted. A name that does not agree while the word does is not a
// miss but a fault: the original calls 0x0045CD20, which is `int3; ret`.
//
// The copies come in two shapes that differ in what they hand back. Eight
// answer the object itself and null on a miss. The other eight answer the word
// at +0x08 -- and on a miss they read it through a null base, which is what
// the original does and why the read here goes through `volatile`: without it
// the compiler is free to conclude the miss cannot happen and to drop the test
// that guards it.
//
// The TypeName is reached by its address. All fifteen of them are ours already
// -- message/ids.cpp restored them -- and the call wants what stands at the
// address, which is our replacement. `OriginalAt` would mean the opposite.

namespace nfs::message {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x0045CD20 -- `int3; ret`, and nothing else.
void Fault() { ::nfs::platform::BreakIntoDebugger(); }

}  // namespace

template <unsigned TypeName>
void* NFS_THISCALL CastOrNull(void* self, unsigned expected) {
    unsigned name = 0;
    CodeAddress<unsigned* (*)(unsigned*)>(TypeName)(&name);
    if (At<unsigned>(self, 0x4) != expected) {
        return nullptr;
    }
    if (At<unsigned>(self, 0x0) == name) {
        return self;
    }
    Fault();
    return nullptr;
}

template <unsigned TypeName>
unsigned NFS_THISCALL CastMember8(void* self, unsigned expected) {
    unsigned name = 0;
    CodeAddress<unsigned* (*)(unsigned*)>(TypeName)(&name);
    unsigned base = 0;
    if (At<unsigned>(self, 0x4) == expected) {
        if (At<unsigned>(self, 0x0) == name) {
            base = reinterpret_cast<unsigned>(self);
        } else {
            Fault();
        }
    }
    return *reinterpret_cast<volatile unsigned*>(base + 0x8u);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0066f240, nfs::message::CastOrNull<0x006244c0u>);
NFS_DIAGNOSTIC_CODE(0x0066f240, nfs::message::CastOrNull<0x006244c0u>);
NFS_BIND_CODE(0x0066f310, nfs::message::CastOrNull<0x004040f0u>);
NFS_DIAGNOSTIC_CODE(0x0066f310, nfs::message::CastOrNull<0x004040f0u>);
NFS_BIND_CODE(0x0066f350, nfs::message::CastOrNull<0x00620ff0u>);
NFS_DIAGNOSTIC_CODE(0x0066f350, nfs::message::CastOrNull<0x00620ff0u>);
NFS_BIND_CODE(0x0066f390, nfs::message::CastOrNull<0x00668650u>);
NFS_DIAGNOSTIC_CODE(0x0066f390, nfs::message::CastOrNull<0x00668650u>);
NFS_BIND_CODE(0x00695a50, nfs::message::CastOrNull<0x006686d0u>);
NFS_DIAGNOSTIC_CODE(0x00695a50, nfs::message::CastOrNull<0x006686d0u>);
NFS_BIND_CODE(0x00695a90, nfs::message::CastOrNull<0x00668850u>);
NFS_DIAGNOSTIC_CODE(0x00695a90, nfs::message::CastOrNull<0x00668850u>);
NFS_BIND_CODE(0x00695ad0, nfs::message::CastOrNull<0x00668750u>);
NFS_DIAGNOSTIC_CODE(0x00695ad0, nfs::message::CastOrNull<0x00668750u>);
NFS_BIND_CODE(0x00695b10, nfs::message::CastOrNull<0x006687d0u>);
NFS_DIAGNOSTIC_CODE(0x00695b10, nfs::message::CastOrNull<0x006687d0u>);

NFS_BIND_CODE(0x00675f20, nfs::message::CastMember8<0x006244c0u>);
NFS_DIAGNOSTIC_CODE(0x00675f20, nfs::message::CastMember8<0x006244c0u>);
NFS_BIND_CODE(0x00675fb0, nfs::message::CastMember8<0x004040f0u>);
NFS_DIAGNOSTIC_CODE(0x00675fb0, nfs::message::CastMember8<0x004040f0u>);
NFS_BIND_CODE(0x00676060, nfs::message::CastMember8<0x00620ff0u>);
NFS_DIAGNOSTIC_CODE(0x00676060, nfs::message::CastMember8<0x00620ff0u>);
NFS_BIND_CODE(0x006760a0, nfs::message::CastMember8<0x00668650u>);
NFS_DIAGNOSTIC_CODE(0x006760a0, nfs::message::CastMember8<0x00668650u>);
NFS_BIND_CODE(0x006a6500, nfs::message::CastMember8<0x006686d0u>);
NFS_DIAGNOSTIC_CODE(0x006a6500, nfs::message::CastMember8<0x006686d0u>);
NFS_BIND_CODE(0x006a6540, nfs::message::CastMember8<0x00668850u>);
NFS_DIAGNOSTIC_CODE(0x006a6540, nfs::message::CastMember8<0x00668850u>);
NFS_BIND_CODE(0x006a6580, nfs::message::CastMember8<0x00668750u>);
NFS_DIAGNOSTIC_CODE(0x006a6580, nfs::message::CastMember8<0x00668750u>);
NFS_BIND_CODE(0x006a65c0, nfs::message::CastMember8<0x006687d0u>);
NFS_DIAGNOSTIC_CODE(0x006a65c0, nfs::message::CastMember8<0x006687d0u>);
