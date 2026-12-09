#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "game/frontend/save/memory_card.h"
#include "game/save/storage.h"
#include "game/save/storage_records.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep11 {
void NFS_THISCALL ResetTriple_f3d1a(void* self);
}  // namespace nfs::sweep11
namespace nfs::sweep31 {
void EnterScreen_560ce0();
}  // namespace nfs::sweep31



// 0x00560DC0, 640 bytes, cdecl, bare `ret` -- one stack word, read at
// 0x00560E0D as [esp+0x60] and never anywhere else. Seven callers; the one at
// 0x005269F5 shows the shape plainly: two words for 0x00660100, its answer
// pushed, `call`, `add esp,0xC`.
//
// One selector, eighteen handlers, all of them on the object whose address --
// not whose contents -- is 0x008F399C (`mov ecx,0x8F399C` before every call).
// The jump goes through the table at 0x00561040, which lies immediately after
// the body and is dense: 0x00560E1F subtracts one and refuses anything above
// 0x11, so the selector runs 1..18 and every other value lands on the same
// place the handlers end at.
//
// Three things are built before the selector is even looked at, and every one
// of them is built whether the handler that uses it runs or not:
//
//   a 0x400-byte block from the allocator (0x00560DC9), whose four interior
//     addresses +0x338, +0x36A, +0x39C and +0x3CE are laid side by side in the
//     frame at 0x00560DDC..0x00560DFB -- fifty bytes apart, which is
//     twenty-five wide characters each;
//   an object at [esp+0x20] built by 0x007F3E70, 0x16 bytes wide;
//   an object at [esp+0x38] built by 0x007F3F10, 0x22 bytes wide, whose first
//     word is then overwritten with the block (0x00560E15) -- so the block is
//     that object's name.
//
// The block is never filled here. Handler 1 hands it to 0x00560980 as the
// title of a message box and the four interior addresses as its lines, and
// that body localises each of them in place; handler 10 hands the second
// object, whose name is the same block, to 0x0054F610. Nothing else looks at
// it, and every handler without exception ends by giving it back
// (0x00652B10).
//
// The buffers here are as wide as the original's own frame makes them --
// 0x18 bytes for the first object, which sits between [esp+0x20] and
// [esp+0x38], and 0x24 for the second, between [esp+0x38] and the return
// address. A callee writing past that would be writing past the original's
// frame too.
//
// Handler 3 is the one piece of arithmetic. 0x007F3D1A builds a twelve-byte
// thing in the frame at [esp+0x4] -- -1 in the first word, a cleared byte at
// +0x4, a cleared word at +0x8 -- and 0x00560E6F..0x00560E87 pushes all three
// of its words after a zero, so the zero is the first argument and the thing
// is the second, third and fourth. 0x00559AC0 takes the third as a byte, which
// is the one byte the builder cleared; the rest of that word is whatever the
// frame held, and it reaches nothing.
//
// Handler 17 passes the same address twice as two separate out-pointers
// (0x00560FFF..0x00561006), and that address is the incoming argument's own
// slot: the selector has already been spent, so MSVC reuses it. Neither word
// written there is read afterwards, so a local stands in its place.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x00652AD0 and 0x00652B10: the allocator and the free, both bare `jmp`
// relays, both reached with one stack word the caller takes back. Replaced by
// ::nfs::memory::runtime::Allocate and Relay_652b10.

// 0x007F3D1A: -1, a cleared byte and a cleared word. thiscall, bare `ret`.
// Replaced by nfs::sweep11::ResetTriple_f3d1a.
using ResetTripleFn = void NFS_THISCALL(void* self);

// The eighteen handlers, in the table's order. Every one of them is reached
// with ecx set to 0x008F399C; the ones declared NFS_STDCALL here are the ones
// whose bodies never read it, and their `ret` operands say so.
using PostBoxFn = void NFS_THISCALL(void* self, void* title, unsigned given,
                                    const void* const* entries);   // ret 0xC
using PlainVoidFn = void();                                        // ret

void* const kOwner = reinterpret_cast<void*>(NFS_AT(data_008F399C));

}  // namespace

void IJoyHelper_EmulateMemoryCardLibrary(int selector) {
    void* const block = ::nfs::memory::runtime::Allocate(0x400u);

    const void* entries[4];
    entries[0] = Bytes(block, 0x338);
    entries[1] = Bytes(block, 0x36a);
    entries[2] = Bytes(block, 0x39c);
    entries[3] = Bytes(block, 0x3ce);

    alignas(4) unsigned char first[0x18];
    ::nfs::save::StorageDiskInfo::Borrow(first).Initialize();

    alignas(4) unsigned char record[0x24];
    reinterpret_cast<::nfs::save::StorageFileRecord*>(record)->Initialize();
    ::nfs::StoreWord(record, 0x0, block);

    switch (selector) {
        case 1:
            ::nfs::CodeAt<PostBoxFn>(0x00560980u)(kOwner, block, 0u, entries);
            break;
        case 2:
            MemoryCard::ReportIdleState();
            break;
        case 3: {
            unsigned triple[3];
            ::nfs::Named<ResetTripleFn>(&::nfs::sweep11::ResetTriple_f3d1a)(triple);
            // The resetter defines only a BYTE in the second word. Preserve
            // its other scratch bits without a C++ indeterminate DWORD read.
            asm volatile("" : "=m"(triple) :: "memory");
            MemoryCard::CompleteHeader({nullptr, triple[0],
                reinterpret_cast<const unsigned char*>(triple)[4], triple[2]});
            break;
        }
        case 4:
            MemoryCard::ReportPairReceived();
            break;
        case 5:
            MemoryCard::CompleteSave(reinterpret_cast<unsigned>(block));
            break;
        case 6:
            MemoryCard::AcknowledgeRecord();
            break;
        case 7:
            MemoryCard::CompleteLoad(static_cast<char*>(block));
            break;
        case 8:
            MemoryCard::CompleteDeletedSave(static_cast<char*>(block));
            break;
        case 9:
            MemoryCard::ReportStatusNotification();
            break;
        case 10:
            MemoryCard::ReceiveDirectoryRecord(
                reinterpret_cast<save::StorageFileRecord*>(record));
            break;
        case 11:
            MemoryCard::CompleteRecordList(nullptr);
            break;
        case 12:
            MemoryCard::DecodeRequestValue(0);
            break;
        case 13:
            MemoryCard::CompleteModeChange(nullptr, nullptr);
            break;
        case 14:
            MemoryCard::HandleStorageMessage(kOwner, first);
            break;
        case 15:
            ::nfs::Named<PlainVoidFn>(&::nfs::sweep31::EnterScreen_560ce0)();
            break;
        case 16:
            MemoryCard::CompleteAutoSave(0, 0, 0);
            break;
        case 17: {
            void* spent = nullptr;
            MemoryCard::ResolveSaveBuffer({block, nullptr, nullptr, &spent, &spent});
            break;
        }
        case 18:
            MemoryCard::OpenSaveSelection(nullptr, reinterpret_cast<void*>(1));
            break;
        default:
            break;
    }

    ::nfs::memory::runtime::Release(block);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00560dc0, nfs::frontend::IJoyHelper_EmulateMemoryCardLibrary);
NFS_DIAGNOSTIC_CODE(0x00560dc0, nfs::frontend::IJoyHelper_EmulateMemoryCardLibrary);
