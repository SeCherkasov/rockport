#include "core/original_data/shared/text_tokens.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
void* NFS_THISCALL Construct_594fd0(void* self, unsigned first, unsigned second, unsigned third, unsigned fourth, unsigned fifth, unsigned sixth);
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// 0x005962B0, 234 bytes, thiscall, `ret 0x10` -- `this` in ecx (`mov esi,ecx`
// at 0x005962CA) and four stack words. Eight callers, all of them in the
// 0x005968E0..0x00597020 band, and every one of them does nothing but `pop`
// and `ret` after the call, so the eax it leaves is a remainder and not an
// answer. Written `void`.
//
// It opens with an SEH frame (`push -1; push 0x872BF4; mov fs:0,esp`) and
// keeps its bookkeeping in two slots it writes and never reads -- [esp+0x8]
// takes the new entry at 0x005962F8 and [esp+0x14] is zeroed at 0x005962FE.
// The frame is not reproduced, following attrib/create.cpp.
//
// Every one of the three 0x00573140 calls is variadic and every one of them
// leaves words standing for the call after it. 'LINE%d_GROUP' takes one
// argument and `add esp,0x8` at 0x005962E2 takes the format and that argument
// off, so the 0x001744B3 and the 1 pushed before it are already in place as
// the third and fourth words of 0x00524920. The same trick runs twice more
// with '%s%d' and the four incoming words: they are pushed at 0x00596331,
// 0x00596336, 0x00596340 and 0x00596341, the format and its two arguments go
// on top, and 0x00573140 takes only what '%s%d' names -- leaving the four
// standing as the last four words of 0x00594FD0.
//
// The entry itself is 0x5C bytes from 0x00652AD0. A null one skips the whole
// middle, and so does a null answer from 0x00594FD0; both land on the
// `xor eax,eax` at 0x00596372, and the splice that follows runs on it
// unchanged -- `mov [eax],ecx` at 0x0059637F writes through the null. That
// null is one GCC can prove, so it takes the barrier from opaque.h.
//
// The link spliced in is the entry's +0x4 (`add eax,0x4` at 0x0059636D), and
// self+0xC -- the count that both '%d' formats used -- is raised last.
namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x00573140: cdecl, bare `ret`, variadic. Ours as nfs::str::HashFormatted.
using HashFormattedFn = unsigned(const char* format, ...);

// 0x00524920: cdecl, bare `ret`, four stack words. Ours as
// nfs::frontend::SelectChildByKey_524920.
using SelectChildFn = void(const char* screen, const void* key,
                           const void* childKey, char alsoClear);

// 0x00652AD0: the general heap, cdecl, one stack word. Ours as
// ::nfs::memory::runtime::Allocate.

// 0x005251E0: cdecl, bare `ret`, two stack words. Ours as
// nfs::frontend::SelectNodeOfKind2_5251e0.
using NodeFn = void*(const char* screen, const void* key);

// 0x00594FD0: thiscall, `ret 0x18`. Ours as nfs::frontend::Construct_594fd0.
using BuildFn = void* NFS_THISCALL(void* self, unsigned first, unsigned second,
                                   unsigned third, unsigned fourth,
                                   unsigned fifth, unsigned sixth);

}  // namespace

void NFS_THISCALL AppendLineEntry_5962b0(void* self, unsigned third,
                                         unsigned fourth, unsigned fifth,
                                         unsigned sixth) {
    const unsigned group = ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
        Text(NFS_AT(rdata_008A0EFC)), At<unsigned>(self, 0xc));  // "LINE%d_GROUP"
    ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
        static_cast<const char*>(At<void*>(self, 0x14)),
        reinterpret_cast<const void*>(group),
        reinterpret_cast<const void*>(0x001744b3u), 1);

    void* const entry = ::nfs::memory::runtime::Allocate(0x5c);

    void* link = nullptr;
    if (entry != nullptr) {
        const unsigned firstKey = ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
            Text(NFS_AT(numberedNameFormat)), Text(NFS_AT(rdata_008A1C94)), At<unsigned>(self, 0xc));
        void* const firstNode = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
            static_cast<const char*>(At<void*>(self, 0x14)),
            reinterpret_cast<const void*>(firstKey));

        const unsigned secondKey = ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
            Text(NFS_AT(numberedNameFormat)), Text(NFS_AT(rdata_008A1C84)), At<unsigned>(self, 0xc));
        void* const secondNode = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
            static_cast<const char*>(At<void*>(self, 0x14)),
            reinterpret_cast<const void*>(secondKey));

        void* const built = ::nfs::Named<BuildFn>(&::nfs::frontend::Construct_594fd0)(
            entry, reinterpret_cast<unsigned>(firstNode),
            reinterpret_cast<unsigned>(secondNode), third, fourth, fifth,
            sixth);
        if (built != nullptr) {
            link = static_cast<unsigned char*>(built) + 4;
        }
    }

    link = ::nfs::Opaque(link);

    void* const tail = At<void*>(self, 0x8);
    void* const head = Field(self, 0x4);
    At<void*>(tail, 0x0) = link;
    At<void*>(head, 0x4) = link;
    At<void*>(link, 0x0) = head;
    At<void*>(link, 0x4) = tail;

    At<unsigned>(self, 0xc) = At<unsigned>(self, 0xc) + 1u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005962b0, nfs::frontend::AppendLineEntry_5962b0);
NFS_DIAGNOSTIC_CODE(0x005962b0, nfs::frontend::AppendLineEntry_5962b0);
