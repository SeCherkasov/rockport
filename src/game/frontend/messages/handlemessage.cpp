#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/frontend/engine/fengine.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089c360.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

void NFS_THISCALL UIWidgetMenu_NotificationMessage(void* self, unsigned message, void* second, unsigned third, unsigned fourth);
void NFS_THISCALL VisitEntries_588d20(void* self);
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// HandleMessage, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using Plain574b30Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00511AE0, 70 bytes. Message handler: on 0x0C407210 the byte at +0x48
// is flipped, the profile flag word (at +0x38 of the profile behind +0x10
// of 0x0091CF90) gets the mask at +0x38 set or cleared by it (0x0056D550,
// thiscall, `ret 0x8`, reads the flag as a byte), UI sound 2 is played
// (0x004AE8F0 on 0x00911FA8, thiscall, `ret 0x4`) and the slot 0xC of
// this runs (thiscall, no words). The first argument is not read.
// Thiscall, `ret 0x8`.
using Flags511ae0Fn = void NFS_THISCALL(void* self, unsigned mask,
                                        unsigned char set);
using Sound511ae0Fn = void NFS_THISCALL(void* self, int sound);

void NFS_THISCALL HandleMessage_511ae0(void* self, unsigned unused,
                                       unsigned message) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C360*>(self);
    static_cast<void>(unused);
    if (message != 0x0c407210u) {
        return;
    }
    const unsigned char flag = object->field_48 == 0 ? 1 : 0;
    object->field_48 = flag;
    void* const profile = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    ::nfs::CodeAt<Flags511ae0Fn>(0x0056d550u)(
        static_cast<unsigned char*>(profile) + 0x38, object->field_38,
        flag);
    ::nfs::CodeAt<Sound511ae0Fn>(0x004ae8f0u)(NFS_OBJ(bss_00911FA8, .field_00), 2);
    Slot<Plain574b30Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend



namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
inline T& OpaqueGlobal(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x005110D0, 0x00511260, 0x00550B30, 0x00588D20, 0x005A5540, 0x007A1FB0,
// 0x005302C0, 0x005A8DB0, 0x00588C90, 0x005A8F60, 0x00562C30, 0x0056DBB0,
// 0x00562FF0, 0x00544270, 0x00527890, 0x00563E90 and 0x00526860 -- thiscall,
// nothing on the stack, bare `ret`.
using OnSelfFn = void NFS_THISCALL(void*);

// 0x0056BC10 -- cdecl, one stack word: the text for a hash.
using LocaliseFn = const char*(unsigned);

// 0x00598970 -- the same shape over seven stack words.
using ReportFn = void(void*, unsigned, int, unsigned, unsigned, unsigned,
                      const char*, ...);

// 0x00525940 and 0x005257F0 -- thiscall, four stack words, `ret 0x10`. The
// second word is a small number at most of the call sites and a record at one
// of them, so it stands here as the word it is.
using OpenFn = void NFS_THISCALL(void*, const char*, unsigned, int, int);

// 0x005A96C0, 0x00587D30, 0x005275B0 and 0x00564070 -- thiscall, four stack
// words,
// `ret 0x10`: the handler the body stands in front of.
using HandlerFn = void NFS_THISCALL(void*, unsigned, void*, unsigned, unsigned);

// 0x00524850 -- cdecl, two stack words, bare `ret`.
using FindFn = void* (void*, unsigned);

// 0x00516C90 -- thiscall, three stack words, `ret 0xc`.

// 0x00512AE0 -- cdecl, one stack word; answers a byte.

// 0x00460C70 -- bStrCpy, cdecl with two stack words.

}  // namespace


}  // namespace nfs::frontend

NFS_BIND_CODE(0x00511ae0, nfs::frontend::HandleMessage_511ae0);
NFS_DIAGNOSTIC_CODE(0x00511ae0, nfs::frontend::HandleMessage_511ae0);
