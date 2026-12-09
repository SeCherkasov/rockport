#include "game/egami/shape_elements.h"
#include "game/frontend/packages/package_manager.h"
#include "game/text/game_language.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/widescreen.h"
#include <stdarg.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL LoadIdentity_5b0040(void* self);;
using LoadIdentity_5b0040Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep08 {
void* NFS_THISCALL IndexInto0xb0Array_56fd60(void* self, unsigned index);
}  // namespace nfs::sweep08



// Leaves from 0x00514000..0x00516A00 that reach outside themselves exactly
// once or twice.
//
// What holds them together is the shape, not a subsystem: each one reads a
// field or two, decides one thing, and hands the work to a single callee.
// Where that callee is already ours it is called by name -- going through
// OriginalAt would land on our own jump and come straight back. Where it is
// still the game's, the address is used with the convention the original's
// stack proves: the operand of the callee's `ret` says how much it takes off,
// and the caller's missing `add esp` says the callee took it.
//
// Cursor sampling and button-gated hit tests are owned by FrontendCursor.
// Surface geometry is owned by FEObject in widgets/feobject_surface.cpp.

namespace nfs::math {
bool PointInsideSpannedBox(float x, float y, const float* corner,
                           const float* span);
}  // namespace nfs::math

namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory


namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::message {
}  // namespace nfs::message

namespace nfs::frontend {
void MarkSubtree(void* node);
void NFS_THISCALL Reset_642d70(void* self);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend

namespace nfs::message {
}  // namespace nfs::message

namespace nfs::frontend {

// 0x008370C0 -- entry N of a container, or a null. Ours
// (frontend/devicetable.cpp), so it is called by name.
char* EntryOfContainer_8370c0(void* container, int index);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

// The game's side of the boundary. Each signature is what the original's
// stack proves, not what the name suggests: a callee that ends in `ret 0x8`
// takes two words off itself, and a caller that does not repair esp after the
// call is the other half of that proof.

// 0x00513B50. Plain `ret`, two words pushed and taken back by the caller.
using Handle513b50 = unsigned(unsigned, unsigned);



// 0x004643D0. The game's vsprintf, which counts its own calls into a pair of
// globals and is not ours; src/game/string/format.cpp reaches it the same way.
using VFormat = int(char*, const char*, va_list);

// 0x005A8BA0 and 0x00585700. Both `ret 0x10`.
using Forward5a8ba0 = unsigned NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                            unsigned);
using Forward585700 = unsigned NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                            unsigned);

// 0x005B0040 is a plain `ret`; 0x0056FD60 is `ret 0x4`.
using Reset5b0040 = unsigned NFS_THISCALL (void*);
using Lookup56fd60 = void* NFS_THISCALL(void*, unsigned);

}  // namespace

// The flag at +0xF6 gates one message value: with the flag set, 0xFFFFFF94 is
// swallowed and answered with itself. Everything else goes on to the handler
// with the object's +0x10 in front of it.
unsigned NFS_THISCALL Dispatch_514240(void* self, unsigned message) {
    if (At<unsigned char>(self, 0xf6) != 0 && message == 0xffffff94u) {
        return message;
    }
    return ::nfs::CodeAt<Handle513b50>(0x00513b50u)(At<unsigned>(self, 0x10),
                                                message);
}

// The singleton's +0xF8 is a table; the argument indexes it. ecx is written
// before it is read, so this takes nothing in it.
unsigned NFS_STDCALL LookupByIndex_514300(unsigned index) {
    void* const table = At<void*>(::nfs::frontend::SingletonAt9b4c08(), 0xf8);
    return reinterpret_cast<unsigned>(
        EntryOfContainer_8370c0(table, static_cast<int>(index)));
}

// The same table walked from zero until it answers zero; the count comes back.
// The singleton is re-read on every step, as the original does.
int CountUntilNull_514320() {
    int count = 0;
    for (;;) {
        void* const table = At<void*>(::nfs::frontend::SingletonAt9b4c08(), 0xf8);
        if (EntryOfContainer_8370c0(table, count) == nullptr) {
            return count;
        }
        ++count;
    }
}

// The two words at +0x33C and +0x340 ride along with the argument into the
// queue that lives at +0x284 of the same object.
unsigned NFS_THISCALL Submit_5145a0(void* self, unsigned argument) {
    auto* const bar = reinterpret_cast<FEScrollBar*>(
        static_cast<unsigned char*>(self) + 0x284);
    return bar->UpdateWithReply(10, __builtin_bit_cast(int, argument),
        __builtin_bit_cast(int, At<unsigned>(self, 0x33c)),
        __builtin_bit_cast(int, At<unsigned>(self, 0x340)));
}

// The same queue, with both words reset to one first and the third argument
// taken from +0x348 instead. The two ones are one register in the original.
unsigned NFS_THISCALL ResetThenSubmit_5145d0(void* self) {
    At<unsigned>(self, 0x340) = 1u;
    At<unsigned>(self, 0x33c) = 1u;
    auto* const bar = reinterpret_cast<FEScrollBar*>(
        static_cast<unsigned char*>(self) + 0x284);
    return bar->UpdateWithReply(10,
        __builtin_bit_cast(int, At<unsigned>(self, 0x348)), 1, 1);
}

// A name looked up by its hash. The null table answers null without hashing.
void* FindByHashedName_514d50(void* table, const char* name) {
    if (table == nullptr) {
        return nullptr;
    }
    const unsigned key = ::nfs::str::HashUpperUnsigned(name);
    return static_cast<::nfs::frontend::FEObject*>(table)->FindScript(reinterpret_cast<void*>(key));
}

// The same lookup with the key already hashed.
void* FindByKey_514d80(void* table, void* key) {
    if (table == nullptr) {
        return nullptr;
    }
    return static_cast<::nfs::frontend::FEObject*>(table)->FindScript(key);
}

// Whether the entry that key names is at or past its bound: +0x10 against
// +0x0C, signed. A missing entry answers no.
bool IsFull_514dc0(void* table, void* key) {
    if (table == nullptr) {
        return false;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(table)->FindScript(key);
    if (entry == nullptr) {
        return false;
    }
    return At<int>(entry, 0x10) >= At<int>(entry, 0xc);
}

// One tag word at +0x24, with a substitute for one particular value while a
// global stands at one. The original writes the substituted case out twice --
// once inline for the literal and once through the register -- and both copies
// do the same thing: store only on a change, and raise the two dirty bits when
// they do.
void SetTagged_515bb0(void* record, unsigned tag) {
    if (record == nullptr) {
        return;
    }
    if (tag == 0x1bb3c514u && ::nfs::text::GameLanguage::Current() == 1u) {
        tag = 0xec617269u;
    }
    if (At<unsigned>(record, 0x24) == tag) {
        return;
    }
    At<unsigned>(record, 0x24) = tag;
    At<unsigned>(record, 0x1c) |= 0x2400000u;
}

// A name copied into the buffer the record's +0x24 points at, bounded at 256.
// CopyN does not terminate a truncated result, and neither did the original.
void CopyName_515e60(void* record, const char* name) {
    if (record == nullptr) {
        return;
    }
    ::nfs::str::CopyN(At<char*>(record, 0x24), name, 0x100u);
    At<unsigned>(record, 0x1c) |= 0x400000u;
}

// One field of the entry the key names, or zero when there is no entry.
//
// The word the original pushes before calling 0x00572070 is not that
// function's argument -- it takes none, and its `ret` is bare. It is the
// stack argument of the lookup that follows, which is why the push, the
// global read and the call have to stay in this order.
unsigned Get8c_515ef0(void* key) {
    void* const entry = ::nfs::frontend::FEPackageManager::Current()->FindPackage(
        static_cast<const char*>(key));
    if (entry == nullptr) {
        return 0u;
    }
    return At<unsigned>(entry, 0x8c);
}

// One bit of one member of the owner's list, found by the member's +0x10.
// The walk does not stop at the first match: the last one wins, which is what
// the original's straight-line loop does. An argument byte of one clears the
// bit and anything else sets it.
void SetFlagById_515f20(void* key, unsigned id, unsigned char enable) {
    void* const owner = ::nfs::frontend::FEPackageManager::Current()->FindPackage(
        static_cast<const char*>(key));
    if (owner == nullptr) {
        return;
    }

    unsigned remaining = At<unsigned>(owner, 0x94);
    void* found = nullptr;
    if (remaining != 0u) {
        void** member = At<void**>(owner, 0x90);
        do {
            void* const candidate = *member;
            if (At<unsigned>(candidate, 0x10) == id) {
                found = candidate;
            }
            ++member;
        } while (--remaining != 0u);
    }
    if (found == nullptr) {
        return;
    }

    unsigned flags = At<unsigned>(found, 0x1c);
    if (enable == 1) {
        flags &= 0xfbffffffu;
    } else {
        flags |= 0x4000000u;
    }
    At<unsigned>(found, 0x1c) = flags;
}

// One word of whatever the bound object answers with.
template <unsigned Offset>
unsigned BoundField(void* self) {
    return At<unsigned>(::nfs::egami::FindShapeElement(self, ::nfs::egami::ShapeElementKind::Image), Offset);
}

// A record copied field by field, in the order the original wrote them --
// +0x08, +0x04, the bytes at +0x16 and +0x14, +0x00, the bytes at +0x15 and
// +0x17, +0x0C, +0x10 -- and then 256 bytes of name from +0x18. The order is
// kept because the two records may be the same one.
char* NFS_THISCALL CopyRecord_5160a0(void* self, void* source) {
    At<unsigned>(self, 0x8) = At<unsigned>(source, 0x8);
    At<unsigned>(self, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned char>(self, 0x16) = At<unsigned char>(source, 0x16);
    At<unsigned char>(self, 0x14) = At<unsigned char>(source, 0x14);
    At<unsigned>(self, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned char>(self, 0x15) = At<unsigned char>(source, 0x15);
    At<unsigned char>(self, 0x17) = At<unsigned char>(source, 0x17);
    At<unsigned>(self, 0xc) = At<unsigned>(source, 0xc);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    return ::nfs::str::CopyN(&At<char>(self, 0x18), &At<char>(source, 0x18),
                             0x100u);
}

// Bit 0x40 of the flags asks for the subtree to be marked; bit 0x10000000 is
// cleared afterwards if it was up, and the dirty bit goes up either way. The
// answer is always yes. ecx is never read, so nothing arrives in it.
bool NFS_STDCALL FEngHideConsoleObjects_Callback(void* record) {
    if ((At<unsigned char>(record, 0x1c) & 0x40u) != 0) {
        ::nfs::frontend::MarkSubtree(record);
        unsigned flags = At<unsigned>(record, 0x1c);
        if ((flags & 0x10000000u) != 0) {
            flags &= 0xefffffffu;
            At<unsigned>(record, 0x1c) = flags;
        }
        At<unsigned>(record, 0x1c) |= 0x400000u;
    }
    return true;
}

// An array of 0x18-byte records, freeing the pointer at +0x10 of every record
// whose +0x08 reads four. The count is signed and a count of zero or less
// walks nothing.
bool NFS_STDCALL FreeTagged_5164f0(unsigned, int count, void* records) {
    if (count > 0) {
        unsigned char* record = static_cast<unsigned char*>(records);
        do {
            if (At<unsigned>(record, 0x8) == 4u) {
                ::nfs::memory::HeapFree(At<void*>(record, 0x10));
            }
            record += 0x18;
            --count;
        } while (count != 0);
    }
    return true;
}

// Forwarded to the global table unless the first argument is one of two names
// that are swallowed. The word pushed ahead of 0x00572070 belongs to the
// forwarding call, not to it.
unsigned NFS_STDCALL ForwardUnlessTagged_516520(unsigned name, unsigned second,
                                                unsigned third,
                                                unsigned fourth) {
    if (name == 0x05922615u || name == 0x7e4d1288u) {
        return name;
    }
    return ::nfs::CodeAt<Forward5a8ba0>(0x005a8ba0u)(
        ::nfs::frontend::FEPackageManager::Current(), name, second,
        third, fourth);
}

// The same forwarding without the two exceptions, to a different receiver.
unsigned NFS_STDCALL Forward_516560(unsigned first, unsigned second,
                                    unsigned third, unsigned fourth) {
    return ::nfs::CodeAt<Forward585700>(0x00585700u)(
        ::nfs::frontend::FEPackageManager::Current(), first, second,
        third, fourth);
}

// The destination reset, then sixteen words copied into it from whatever the
// global table answers for the name's low word. A zero low word, or a name the
// table does not know, leaves the destination as the reset left it. The answer
// is always yes.
bool NFS_STDCALL CopySixteen_5165a0(unsigned name, void* destination) {
    ::nfs::Named<::nfs::frontend::LoadIdentity_5b0040Fn>(&::nfs::frontend::LoadIdentity_5b0040)(destination);
    if (static_cast<unsigned short>(name) == 0) {
        return true;
    }
    void* const source = ::nfs::Named<Lookup56fd60>(&::nfs::sweep08::IndexInto0xb0Array_56fd60)(
        *reinterpret_cast<void**>(NFS_AT_INT(bss_0091CFA8)), name);
    if (source == nullptr) {
        return true;
    }
    At<unsigned>(destination, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(destination, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned>(destination, 0x08) = At<unsigned>(source, 0x08);
    At<unsigned>(destination, 0x0c) = At<unsigned>(source, 0x0c);
    At<unsigned>(destination, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(destination, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(destination, 0x18) = At<unsigned>(source, 0x18);
    At<unsigned>(destination, 0x1c) = At<unsigned>(source, 0x1c);
    At<unsigned>(destination, 0x20) = At<unsigned>(source, 0x20);
    At<unsigned>(destination, 0x24) = At<unsigned>(source, 0x24);
    At<unsigned>(destination, 0x28) = At<unsigned>(source, 0x28);
    At<unsigned>(destination, 0x2c) = At<unsigned>(source, 0x2c);
    At<unsigned>(destination, 0x30) = At<unsigned>(source, 0x30);
    At<unsigned>(destination, 0x34) = At<unsigned>(source, 0x34);
    At<unsigned>(destination, 0x38) = At<unsigned>(source, 0x38);
    At<unsigned>(destination, 0x3c) = At<unsigned>(source, 0x3c);
    return true;
}

// The third argument's first byte is cleared before the lookup; the second is
// never read. The word pushed is the lookup's argument, not 0x00572070's.
void* NFS_STDCALL ClearThenForward_516840(void* key, void*, char* out) {
    *out = 0;
    return ::nfs::frontend::FEPackageManager::Current()->Image(static_cast<const char*>(key));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00514240, nfs::frontend::Dispatch_514240);
NFS_DIAGNOSTIC_CODE(0x00514240, nfs::frontend::Dispatch_514240);
NFS_BIND_CODE(0x00514300, nfs::frontend::LookupByIndex_514300);
NFS_DIAGNOSTIC_CODE(0x00514300, nfs::frontend::LookupByIndex_514300);
NFS_BIND_CODE(0x00514320, nfs::frontend::CountUntilNull_514320);
NFS_DIAGNOSTIC_CODE(0x00514320, nfs::frontend::CountUntilNull_514320);
NFS_BIND_CODE(0x005145a0, nfs::frontend::Submit_5145a0);
NFS_DIAGNOSTIC_CODE(0x005145a0, nfs::frontend::Submit_5145a0);
NFS_BIND_CODE(0x005145d0, nfs::frontend::ResetThenSubmit_5145d0);
NFS_DIAGNOSTIC_CODE(0x005145d0, nfs::frontend::ResetThenSubmit_5145d0);
NFS_BIND_CODE(0x00514d50, nfs::frontend::FindByHashedName_514d50);
NFS_DIAGNOSTIC_CODE(0x00514d50, nfs::frontend::FindByHashedName_514d50);
NFS_BIND_CODE(0x00514d80, nfs::frontend::FindByKey_514d80);
NFS_DIAGNOSTIC_CODE(0x00514d80, nfs::frontend::FindByKey_514d80);
NFS_BIND_CODE(0x00514dc0, nfs::frontend::IsFull_514dc0);
NFS_DIAGNOSTIC_CODE(0x00514dc0, nfs::frontend::IsFull_514dc0);



NFS_BIND_CODE(0x00515bb0, nfs::frontend::SetTagged_515bb0);
NFS_DIAGNOSTIC_CODE(0x00515bb0, nfs::frontend::SetTagged_515bb0);
// src/game/frontend/legacy/records.cpp reaches this function by address; with the hook in place
// that call site names the code that lives there -- `CodeAt`.
NFS_BIND_CODE(0x00515e60, nfs::frontend::CopyName_515e60);
NFS_DIAGNOSTIC_CODE(0x00515e60, nfs::frontend::CopyName_515e60);
NFS_BIND_CODE(0x00515ef0, nfs::frontend::Get8c_515ef0);
NFS_DIAGNOSTIC_CODE(0x00515ef0, nfs::frontend::Get8c_515ef0);
NFS_BIND_CODE(0x00515f20, nfs::frontend::SetFlagById_515f20);
NFS_DIAGNOSTIC_CODE(0x00515f20, nfs::frontend::SetFlagById_515f20);

NFS_BIND_CODE(0x00516030, nfs::frontend::BoundField<0x18>);
NFS_DIAGNOSTIC_CODE(0x00516030, nfs::frontend::BoundField<0x18>);
NFS_BIND_CODE(0x00516040, nfs::frontend::BoundField<0x1c>);
NFS_DIAGNOSTIC_CODE(0x00516040, nfs::frontend::BoundField<0x1c>);

NFS_BIND_CODE(0x005160a0, nfs::frontend::CopyRecord_5160a0);
NFS_DIAGNOSTIC_CODE(0x005160a0, nfs::frontend::CopyRecord_5160a0);
NFS_BIND_CODE(0x00516230, nfs::frontend::FEngHideConsoleObjects_Callback);
NFS_DIAGNOSTIC_CODE(0x00516230, nfs::frontend::FEngHideConsoleObjects_Callback);
NFS_BIND_CODE(0x005164f0, nfs::frontend::FreeTagged_5164f0);
NFS_DIAGNOSTIC_CODE(0x005164f0, nfs::frontend::FreeTagged_5164f0);
NFS_BIND_CODE(0x00516520, nfs::frontend::ForwardUnlessTagged_516520);
NFS_DIAGNOSTIC_CODE(0x00516520, nfs::frontend::ForwardUnlessTagged_516520);
NFS_BIND_CODE(0x00516560, nfs::frontend::Forward_516560);
NFS_DIAGNOSTIC_CODE(0x00516560, nfs::frontend::Forward_516560);
NFS_BIND_CODE(0x005165a0, nfs::frontend::CopySixteen_5165a0);
NFS_DIAGNOSTIC_CODE(0x005165a0, nfs::frontend::CopySixteen_5165a0);
NFS_BIND_CODE(0x00516840, nfs::frontend::ClearThenForward_516840);
NFS_DIAGNOSTIC_CODE(0x00516840, nfs::frontend::ClearThenForward_516840);
