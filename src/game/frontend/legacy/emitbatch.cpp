#include "game/frontend/scripts/fekeytrack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/original_data/objects.h"

// Hand a batch of entries to whoever draws them, and say afterwards what the
// batch turned out to need.
//
// 0x005BEC90 walks the entries of one batch and calls out once per entry. It
// takes two decisions and records three bits, and nothing else:
//
//   -- the byte at +0x14 of the owner picks which pass this is. One pass
//      sends every entry to a single routine and watches a flag as it goes;
//      the other picks the routine per entry, from the kind in the entry's
//      third byte;
//   -- the first entry of the batch is handled before the loop and separately
//      from it, with the plain destination rather than the one the entry's
//      own offset points at. It is not skipped by the loop afterwards: the
//      loop starts at the same entry again.
//
// thiscall, `ret 0x8`, no answer -- both of its callers write eax in the
// instruction after the call.
//
// The three bits it records live in the flags word at +0x1C of the node:
//
//   0x00800000  set when the leading entry was sent down the marked path,
//               and otherwise cleared;
//   0x01000000  set when some entry in the batch did NOT carry 0x80 in its
//               flag byte -- that is what the running AND against 0x80 is
//               for, and it answers "all of them" or "not all of them";
//   0x02000000  set at the end when any of the three bits above it is set.
//
// Two of the three are cleared through the word at 0x008F5798 rather than by
// a plain mask: `global | 0xFF7FFFFF` leaves the bit standing wherever that
// word has it. So a bit set there is a bit this function is not allowed to
// clear -- a hold from outside, not a constant.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The three emitters. All cdecl, three arguments, plain `ret`, no answer.
using EmitFn = void(void* entry, void* context, void* target);
constexpr unsigned kEmitKindA = 0x005b5840u;   // kind 0
constexpr unsigned kEmitKindB = 0x005b9d10u;   // kinds 1 and 3

constexpr auto kHold = NFS_DATA_LOCATION(data_008F5798);

// The tail all three exits share: if any of the three bits below it stands,
// the word gets 0x02000000 as well.
void Finish(void* node) {
    const unsigned flags = At<unsigned>(node, 0x1c);
    if ((flags & 0x1c00000u) != 0u) {
        At<unsigned>(node, 0x1c) = flags | 0x2000000u;
    }
}

}  // namespace

// 0x005BEC90: `void EmitBatch(Owner* self, Node* node, Batch* batch)`
void NFS_THISCALL EmitBatch_5bec90(void* self, void* node, void* batch) {
    auto* const fepackage = static_cast<FEPackage*>(self);
    void* const context = At<void*>(batch, 0x10);
    unsigned char* entry = At<unsigned char*>(batch, 0x20);
    unsigned char* const target = At<unsigned char*>(node, 0x2c);

    if (fepackage->field_14 != 0) {
        // -- the pass that sends everything to one routine.
        if (entry != nullptr && (At<unsigned>(entry, 0x04) & 0xff000000u) == 0u) {
            if (At<signed char>(entry, 0x03) < 0) {
                At<unsigned>(node, 0x1c) &= Global<unsigned>(NFS_LOCATION_ADDRESS(kHold)) | 0xff7fffffu;
            } else {
                At<unsigned>(node, 0x1c) |= 0x800000u;
            }
            FEKeyTrack::SampleUntilFinished(
                reinterpret_cast<FEKeyTrack*>(entry),
                static_cast<int>(reinterpret_cast<unsigned>(context)), target);
        } else {
            At<unsigned>(node, 0x1c) &= Global<unsigned>(NFS_LOCATION_ADDRESS(kHold)) | 0xff7fffffu;
        }

        unsigned every = 0x80u;
        unsigned char count = 0;
        if (At<void*>(At<void*>(node, 0x2c), 0x0c) != nullptr) {
            count = At<unsigned char>(batch, 0x1c);
        }
        if (count != 0) {
            unsigned left = count;
            do {
                const unsigned flags = At<unsigned char>(entry, 0x03);
                const int offset = At<signed char>(entry, 0x07);
                every &= flags;
                FEKeyTrack::SampleUntilFinished(
                    reinterpret_cast<FEKeyTrack*>(entry),
                    static_cast<int>(reinterpret_cast<unsigned>(context)),
                    target + offset * 4);
                entry += 0x38;
            } while (--left != 0);

            if (every == 0u) {
                // Not every entry carried the bit.
                At<unsigned>(node, 0x1c) |= 0x1000000u;
                Finish(node);
                return;
            }
        }
        At<unsigned>(node, 0x1c) &= Global<unsigned>(NFS_LOCATION_ADDRESS(kHold)) | 0xfeffffffu;
        Finish(node);
        return;
    }

    // -- the pass that picks the routine from the entry's own kind.
    if (entry != nullptr && (At<unsigned>(entry, 0x04) & 0xff000000u) == 0u) {
        const unsigned kind = At<unsigned char>(entry, 0x02);
        if (kind == 0) {
            ::nfs::CodeAt<EmitFn>(kEmitKindA)(entry, context, target);
        } else if (kind == 1 || kind == 3) {
            ::nfs::CodeAt<EmitFn>(kEmitKindB)(entry, context, target);
        }
    }

    unsigned char count = 0;
    if (At<void*>(At<void*>(node, 0x2c), 0x0c) != nullptr) {
        count = At<unsigned char>(batch, 0x1c);
    }
    if (count != 0) {
        unsigned left = count;
        do {
            const int offset = At<signed char>(entry, 0x07);
            unsigned char* const place = target + offset * 4;
            const unsigned kind = At<unsigned char>(entry, 0x02);
            if (kind == 0) {
                ::nfs::CodeAt<EmitFn>(kEmitKindA)(entry, context, place);
            } else if (kind == 1 || kind == 3) {
                ::nfs::CodeAt<EmitFn>(kEmitKindB)(entry, context, place);
            }
            entry += 0x38;
        } while (--left != 0);
    }

    Finish(node);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bec90, nfs::frontend::EmitBatch_5bec90);
NFS_DIAGNOSTIC_CODE(0x005bec90, nfs::frontend::EmitBatch_5bec90);
