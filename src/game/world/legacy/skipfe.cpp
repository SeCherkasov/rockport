#include "game/frontend/online/onlineracer.h"
// 0x00760B20 -- the constructor of the world's front-end skip record, of
// zWorld.obj.
//
// thiscall, three stack arguments, `ret 0xC` at 0x00760C9B, answering `this`.
// One caller, 0x00761700. The first two arguments are bytes read out of their
// stack words, the third a pointer to four words that name the record.
//
// The base opens itself (0x0074D510, still the game's), two sub-objects at
// +0xFAC and +0x1168 open theirs, and the fields between +0x1144 and +0x1264
// take their starting values. Two of them are -1.0f written as a bit pattern,
// which is how the original writes them (`mov eax,0xbf800000`) and why they
// go through StoreWord here.
//
// The block at +0x1168 is then cleared by `rep stos DWORD` for 0x30 words --
// over the sub-object that was just opened on it, which is what the original
// does -- so the fill keeps the word form the original chose.
//
// The last four words are a name, and where it comes from depends on
// ds:0x00926064: raised, the original copies two words from 'SkipFE' and
// two from the following cull descriptor. Otherwise it copies the caller's
// four words, or zero if there is no caller-provided name.
//
// The C++ exception frame (0x00760B20..0x00760B35, the state word at
// 0x00760B4D and the unregistration at 0x00760C91) is unwind bookkeeping; the
// module is built -fno-exceptions.

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Reset_581c20(void* self);;
using Reset_581c20Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Clear_56db40(void* self);;
using Clear_56db40Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

unsigned Word(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// 0x0074D510 -- thiscall, one stack argument, `ret 0x4`. Still the game's.
using BaseFn = void NFS_THISCALL(void* self, int flag);
// 0x00581C20 and 0x0056DB40 -- thiscall, no stack arguments, bare `ret`. Both
// ours, since frontend/test.cpp and frontend/renderslots.cpp.
using OpenFn = void* NFS_THISCALL (void* self);

constexpr auto kFlag = NFS_DATA_LOCATION(bss_00926064);
constexpr auto kLiteral = NFS_DATA_LOCATION(rdata_008B5364);
constexpr auto kCullDescriptor = NFS_DATA_LOCATION(rdata_008B536C);
constexpr unsigned kMinusOne = 0xbf800000u;
constexpr unsigned kName = 0x1156u;

}  // namespace

void* NFS_THISCALL BuildSkipRecord_760b20(void* self, unsigned char first,
                                          unsigned char second,
                                          const void* source) {
    ::nfs::CodeAt<BaseFn>(0x0074d510u)(self, 0);
    ::nfs::Named<::nfs::frontend::Reset_581c20Fn>(&::nfs::frontend::Reset_581c20)(Field(self, 0xfacu));
    ::nfs::Named<::nfs::frontend::Clear_56db40Fn>(&::nfs::frontend::Clear_56db40)(Field(self, 0x1168u));

    At<unsigned>(self, 0x1254u) = 0;
    At<unsigned>(self, 0x1258u) = 0;
    At<unsigned>(self, 0x125cu) = 0;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1148 = first;
    At<unsigned char>(self, 0x1154u) = second;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1149 = 0xff;
    At<unsigned>(self, 0x114cu) = 0x64;
    At<unsigned>(self, 0x1150u) = 0;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1144 = 0;
    At<unsigned char>(self, 0x1155u) = 0;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1228 = 0;
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1260 = 0;
    At<unsigned>(self, 0x1250u) = 0;
    At<unsigned>(self, 0x1258u) = 0;
    At<unsigned>(self, 0x1254u) = 0;

    // 0x00760BCC. Both of these are -1.0f, and the original moves the bits.
    ::nfs::StoreWord(self, 0x124cu, kMinusOne);
    ::nfs::StoreWord(&static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1264, 0u, kMinusOne);
    for (unsigned offset = 0x122cu; offset <= 0x1248u; offset += 4) {
        ::nfs::StoreWord(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_122c.words, offset - 0x122cu, 0u);
    }
    At<unsigned>(self, 0x125cu) = 0;

    // 0x00760C15. Thirty-two words, in the word form the original chose.
    ::nfs::FillWords(Field(self, 0x1168u), 0u, 0x30u);

    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kFlag)) != 0) {
        const auto* const literal = reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kLiteral));
        const auto* const cullDescriptor =
            reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kCullDescriptor));
        ::nfs::StoreWord(self, kName, Word(literal, 0));
        ::nfs::StoreWord(self, kName + 4, Word(literal, 4));
        ::nfs::StoreWord(self, kName + 8, Word(cullDescriptor, 0));
        ::nfs::StoreWord(self, kName + 12, Word(cullDescriptor, 4));
    } else if (source != nullptr) {
        for (unsigned step = 0; step < 4; ++step) {
            ::nfs::StoreWord(self, kName + step * 4, Word(source, step * 4));
        }
    } else {
        for (unsigned step = 0; step < 4; ++step) {
            ::nfs::StoreWord(self, kName + step * 4, 0u);
        }
    }
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00760b20, nfs::world::BuildSkipRecord_760b20);
NFS_DIAGNOSTIC_CODE(0x00760b20, nfs::world::BuildSkipRecord_760b20);
