#include "game/net/sessions/online_manager_storage.h"
#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "game/frontend/online/onlineracer.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL PackStateRecord_733f40(void* self, void* writer, int mask, unsigned level);
}  // namespace nfs::net
namespace nfs::time {
}  // namespace nfs::time



// A thirty-seventh slice of the 0x0065A470..0x007661D0 band; the file header
// of band65a470.cpp describes the band.
//
// One body: 0x00754A80, the recursive state serialiser.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007EC1BD and 0x007EC1C8, both `add ecx,0x4; push ecx; call ds:0x89xxxx;
// ret` -- three instructions apiece, thiscall with no stack arguments.  The
// two imported slots at 0x008901B8 and 0x008901BC are the enter and the leave
// of a critical section; the section itself sits four bytes into the object
// the caller hands over in ecx.
using LockFn = void NFS_THISCALL(void* section);

// 0x0078B2C0: `call ds:0x008900A4; sub eax,ds:0x009B40D8; ret` -- the
// millisecond clock, less the base the game recorded at start.  It takes no
// argument at all and never touches ecx, but the original loads ecx with
// 0x009B42A4 before the call, so the declaration keeps the argument: what is
// reproduced here is the call the game makes, not the one it needs.
using TickCountFn = unsigned NFS_THISCALL(void* owner);



// 0x00733F40, `ret 0xC` -- thiscall on the record, three stack arguments
// (writer, mode, flag).  It reads the mode argument as a byte (`mov bl,BYTE
// PTR [esp+0x4c]`), copies the flag into record+0x73 and writes the record
// out through the same bit writer.  Still an address here: 0x00733F40 is in
// the same batch as this body and has not been restored yet.
using WriteRecordFn = void NFS_THISCALL(void* record, void* writer, int mode, unsigned flag);

// 0x00754A80 itself.  The original recurses through the address, so the
// recursion below goes through `CodeAt` and not through the name: if this
// address is ever yielded to a neighbouring plugin, the inner call has to
// follow the outer one.
using SelfFn = void NFS_THISCALL(void* self, void* writer, int mode);

// The `rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]` at 0x00754ADD, one
// instruction rather than a loop: at -O3 any loop here becomes a call to
// memcpy, and the original makes no call there.
inline void CopyWords(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}

}  // namespace

// 0x00754A80, `ret 0x8` -- thiscall, two stack arguments.  One caller besides
// itself, 0x007552A0; the recursion at 0x00754BB8 is the other.
//
// It serialises one node of a state tree into a bit writer and then walks the
// map at self+0xF6C, doing the same for every child.  The whole thing runs
// under the critical section reached through self+0xF90.
//
// Fields of the owner:
//
//     +0x0000 the array of 0x74-byte records this object is built out of;
//             the live one is at index self+0xF88
//     +0x0E80 the snapshot the live record is copied into once it has been
//             written out -- 0x1D words, exactly the 0x74 bytes of a record
//     +0x0F6C std::map<int, Object*>; +0x04 is _Myhead, and a node is the
//             usual MSVC 7.1 shape: _Left +0x00, _Parent +0x04, _Right +0x08,
//             key +0x0C, mapped pointer +0x10, _Color +0x14, _Isnil +0x15
//     +0x0F7C the live record, cached here for the copy below
//     +0x0F88 index of the live record
//     +0x0F90 the object whose +0x04 is the critical section
//     +0x0F98 the timestamp this write happened at
//     +0x0F9D a flag handed to the record writer
//     +0x0F9E a flag written out as a single bit
//
// Two globals carry the widths: 0x009B183C bits for the first identifier and
// 0x009B16F8 for the second.  The identifiers themselves are looked up by
// scanning two tables for the key -- fifteen entries at 0x009B08A8 for the
// node key, seven at 0x008B2BE0 for the child's own type at child+0xF68 --
// and the found index, not the key, is what goes into the stream.  That is
// what keeps the stream narrow: the widths above are the widths of an index.
//
// The first scan is unrolled five wide in the original (0x00754B15..0x754B48,
// `add eax,0x5; cmp eax,0xf; jl`), so it covers indices zero through fourteen
// and answers fifteen on a miss.  The `cmp eax,0x10; je` right after it is
// therefore dead: nothing in the loop can produce sixteen, and the skip it
// guards is never taken.  It is not reproduced, because it cannot run; what is
// reproduced is the miss answering fifteen, which is a real index as far as
// the range object at 0x009B1710 is concerned.
void NFS_THISCALL WriteStateTree_754a80(void* self, void* writer, int mode) {
    ::nfs::thread::SystemMutex::Lock(At<void*>(self, 0xf90u));

    void* record = static_cast<unsigned char*>(self) + At<int>(self, 0xf88u) * 0x74;
    const unsigned flag = static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9d;
    At<void*>(self, 0xf7cu) = record;

    ::nfs::Named<WriteRecordFn>(&::nfs::net::PackStateRecord_733f40)(record, writer, mode, flag);
    ::nfs::net::BitStreamRecord::Write(writer, static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9e, 1u);

    // The copy takes its source from the field and not from the local: the
    // record writer above was handed the same pointer and is free to have
    // moved it.
    CopyWords(static_cast<unsigned char*>(self) + 0xe80u, At<void*>(self, 0xf7cu), 0x1du);

    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f98 =
        ::nfs::CodeAt<TickCountFn>(0x0078b2c0u)(reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress())) -
        NFS_OBJ(onlineManagerStorage, .field_1C[1]);

    void* map = At<void*>(self, 0xf6cu);
    if (map != nullptr) {
        void* node = At<void*>(At<void*>(map, 0x04u), 0x00u);
        while (node != At<void*>(map, 0x04u)) {
            const int key = At<int>(node, 0x0cu);

            const int* nodeIds = reinterpret_cast<const int*>(NFS_AT(bss_009B08A8));
            asm("" : "+r"(nodeIds));
            int slot = 0;
            while (slot < ::nfs::copy::OnlineRacerKeyStorage::KeyCount && nodeIds[slot] != key) {
                ++slot;
            }

            ::nfs::net::BitStreamRecord::Write(
                writer,
                static_cast<unsigned>(
                    reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
                        reinterpret_cast<void*>(NFS_AT(
                            onlineManagerStorage,
                            __builtin_offsetof(::nfs::copy::Bss_009B0FA0,
                                field_80[111].field_00[0]))))->Encode(slot)),
                Global<unsigned>(NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[129].field_0C))));

            void* child = At<void*>(node, 0x10u);
            const int kind = At<int>(child, 0xf68u);

            const int* kindIds = reinterpret_cast<const int*>(NFS_AT(rdata_008B2BE0));
            asm("" : "+r"(kindIds));
            int kindSlot = 0;
            while (kindSlot < 7 && kindIds[kindSlot] != kind) {
                ++kindSlot;
            }

            ::nfs::net::BitStreamRecord::Write(
                writer,
                static_cast<unsigned>(
                    reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
                        reinterpret_cast<void*>(NFS_AT(
                            onlineManagerStorage,
                            __builtin_offsetof(::nfs::copy::Bss_009B0FA0,
                                field_80[90].field_0C))))->Encode(kindSlot)),
                Global<unsigned>(NFS_AT(onlineManagerStorage, 0x758)));

            ::nfs::Named<SelfFn>(&::nfs::net::WriteStateTree_754a80)(child, writer, mode);

            // std::map<>::iterator::operator++, inlined by MSVC 7.1 at
            // 0x00754BBD.  The head node has _Isnil set, which is both the
            // guard at the top and the stop condition of the climb.
            if (At<unsigned char>(node, 0x15u) == 0) {
                void* right = At<void*>(node, 0x08u);
                if (At<unsigned char>(right, 0x15u) == 0) {
                    void* left = At<void*>(right, 0x00u);
                    while (At<unsigned char>(left, 0x15u) == 0) {
                        right = left;
                        left = At<void*>(right, 0x00u);
                    }
                    node = right;
                } else {
                    void* parent = At<void*>(node, 0x04u);
                    if (At<unsigned char>(parent, 0x15u) == 0) {
                        while (node == At<void*>(parent, 0x08u)) {
                            node = parent;
                            parent = At<void*>(parent, 0x04u);
                            if (At<unsigned char>(parent, 0x15u) != 0) {
                                break;
                            }
                        }
                    }
                    node = parent;
                }
            }

            // The original re-reads self+0xF6C here rather than keeping the
            // map in a register, so the loop notices if the recursion above
            // replaced it.
            map = At<void*>(self, 0xf6cu);
        }
    }

    ::nfs::thread::SystemMutex::Unlock(At<void*>(self, 0xf90u));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00754a80, nfs::net::WriteStateTree_754a80);
NFS_DIAGNOSTIC_CODE(0x00754a80, nfs::net::WriteStateTree_754a80);
