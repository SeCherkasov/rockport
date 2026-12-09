#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/text/fewidestring.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend


namespace nfs::frontend {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}


}  // namespace





// ---------------------------------------------------------------------------
// 0x005BF060. The message sink of the object at +0x0C: a two-letter tag in
// the first word of the message picks what the second word means.
//
// The tags read as ASCII pairs -- "Sb", "SH", "SL", "Sj", "Sl", "St", "Sw" --
// and the original compares them as numbers with a three-way split around
// "Sj", which is what the two `jg`/`je` at the top are.
void NFS_THISCALL Dispatch_5bf060(void* self, const void* message) {
    void* const target = At<void*>(self, 0xc);
    const unsigned tag = At<unsigned short>(message, 0x0);
    const unsigned value = At<unsigned>(message, 0x4);

    switch (tag) {
    case 0x6253u:  // "Sb"
        static_cast<FEString*>(target)->text.SetLength(value);
        return;

    case 0x4c53u:  // "SL"
        if (At<unsigned char>(self, 0x9) != 0u) {
            static_cast<FEString*>(target)->SetLabel(
                static_cast<const char*>(message) + 0x4);
        }
        return;

    case 0x4853u: {  // "SH"
        At<unsigned>(target, 0x1c) |= 0x400000u;
        At<unsigned>(target, 0x60) = value;
        void* const listener = Global<void*>(NFS_AT(bss_0091DD08));
        if (listener != nullptr) {
            // The first slot of the listener's own table, reached with the
            // target as the single stack argument.
            using SlotFn = void NFS_THISCALL(void*, void*);
            SlotFn* const slot =
                *reinterpret_cast<SlotFn* const*>(At<void*>(listener, 0x0));
            slot(listener, target);
        }
        return;
    }

    case 0x6a53u:  // "Sj"
        At<unsigned>(target, 0x6c) = value;
        return;

    case 0x6c53u:  // "Sl"
        At<unsigned>(target, 0x70) = value;
        return;

    case 0x7453u:  // "St"
        reinterpret_cast<::nfs::frontend::FEWideString*>(
            static_cast<unsigned char*>(target) + 0x64)->AssignWide(
                reinterpret_cast<const unsigned short*>(
                    static_cast<const unsigned char*>(message) + 0x4));
        return;

    case 0x7753u:  // "Sw"
        At<unsigned>(target, 0x74) = value;
        return;

    default:
        return;
    }
}

// ---------------------------------------------------------------------------
// 0x005C08B0. Give the object's own list of five-word records back and build
// it again out of fresh pool nodes, in the same order.
//
// The head the walk starts from is the tail link of the record at +0x30 when
// the flag at +0x2C says the record is indirect; the original tests that flag
// twice, once inlined and once inside 0x005AD440.
void NFS_THISCALL RebuildRecords_5c08b0(void* self) {
    if (At<unsigned char>(self, 0x2c) == 0u) {
        return;
    }

    void* const record = At<void*>(self, 0x30);
    void* source;
    if (At<unsigned char>(record, 0x4) == 0u) {
        source = At<void*>(record, 0x8);
    } else {
        source = FERefList::ResolveHead(
            static_cast<FERefList*>(At<void*>(record, 0x8)));
    }

    ::nfs::StoreWord<unsigned>(self, 0x30, 0u);
    ::nfs::StoreWord<unsigned>(self, 0x34, 0u);
    At<unsigned char>(self, 0x2c) = 0u;

    while (source != nullptr) {
        // The pool answers with null when it is out of blocks, and the
        // original walks straight on into the write below rather than
        // stopping. Kept opaque so that -O3 cannot decide the writes are
        // unreachable and drop the rest of the loop with them.
        void* const node = ::nfs::Opaque(
            ::nfs::CodeAt<void* NFS_THISCALL(void*)>(0x005bffe0u)(
                ::nfs::OpaqueAt<void>(NFS_AT(bss_0091DD2C))));
        if (node != nullptr) {
            ::nfs::StoreWord<unsigned>(node, 0x4, 0xabadcafeu);
            ::nfs::StoreWord<unsigned>(node, 0x8, 0xabadcafeu);
            At<unsigned>(node, 0x0) = NFS_AT(rdata_008A2C14, 0x10);
        }

        At<unsigned>(node, 0x0c) = At<unsigned>(source, 0x0c);
        At<unsigned>(node, 0x10) = At<unsigned>(source, 0x10);
        At<unsigned>(node, 0x14) = At<unsigned>(source, 0x14);
        At<unsigned>(node, 0x18) = At<unsigned>(source, 0x18);
        At<unsigned>(node, 0x1c) = At<unsigned>(source, 0x1c);

        // The same splice as LinkOnTail, but over the object's own head and
        // tail at +0x30 and +0x34 and with no count to keep.
        void* const tail = At<void*>(self, 0x34);
        if (tail != nullptr) {
            void* const after = At<void*>(tail, 0x4);
            At<void*>(node, 0x4) = after;
            if (after != nullptr) {
                At<void*>(after, 0x8) = node;
            }
            At<void*>(node, 0x8) = tail;
            At<void*>(tail, 0x4) = node;
        } else {
            void* const head = At<void*>(self, 0x30);
            At<void*>(node, 0x4) = head;
            if (head != nullptr) {
                At<void*>(head, 0x8) = node;
            }
            At<void*>(node, 0x8) = nullptr;
            At<void*>(self, 0x30) = node;
        }
        if (At<void*>(self, 0x34) == tail) {
            At<void*>(self, 0x34) = node;
        }

        source = At<void*>(source, 0x4);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bf060, nfs::frontend::Dispatch_5bf060);
NFS_DIAGNOSTIC_CODE(0x005bf060, nfs::frontend::Dispatch_5bf060);
NFS_BIND_CODE(0x005c08b0, nfs::frontend::RebuildRecords_5c08b0);
NFS_DIAGNOSTIC_CODE(0x005c08b0, nfs::frontend::RebuildRecords_5c08b0);
