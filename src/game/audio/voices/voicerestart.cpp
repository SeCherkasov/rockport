#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int LookupRange_82fe00(int id, int fallback, int allowRewrite);
int Restart_82ff80(void* voice);
int StepPastMarkers_830260(int position, int wanted, int carried, int flags);
}  // namespace nfs::audio



// 0x00830440, 335 bytes, cdecl over a bare `ret` at 0x0083058E. One argument:
// the only incoming slot read is [ebp+0x8] at 0x00830449, and it is reused as a
// local from 0x00830467 on. One caller, 0x0082E510.
//
// It re-seeds one voice's position and restarts it, and it can put everything
// back: the entry is 0x140 bytes and is copied whole into the frame before
// anything is touched (0x0083047F), together with the word at
// context+0x1100 -- the two are restored side by side at 0x00830575 when the
// restart fails. Both copies are `rep movs DWORD` over 0x50 words, so both are
// the word form of `src/core/fill.h` and not the block one.
//
// The context is the pointer at 0x009C2964 and the entry is its +0x40 table,
// indexed by the argument. An entry whose signed word at +0x04 is already
// negative is left alone (0x0083046A).
//
// The record that word points at is found through two tables on the context --
// the count at (context+0x18)+0x12 bounds it and (context+0x1C) holds the word
// offsets -- and comes out null when the word is out of range (0x0083049F).
// The null is then dereferenced on the very next branch (0x008304BE) if the
// field below is positive, so it is a null the original really can read; the
// barrier keeps GCC from folding the branch that produced it away, which is
// the one thing it would be free to do here.
//
// The word at entry+0x08 carries two things. Bit 27 gives a sign: set is one,
// clear is minus one (`neg`/`sbb` at 0x008304AC, which is that and nothing
// else). Bits 24..20 give a signed five-bit count (`shl 7`, `sar 0x1B`). A
// positive count whose record allows it -- bit 1 of record+0x0C -- and which
// fits inside the record's own product of a nibble at +0x04 and a byte at
// +0x07 is taken as the sign instead, and skips the recomputation entirely
// (0x008304D8).
//
// Otherwise the position is looked up again by 0x0082FE00, and a negative
// answer is reported through the hook at 0x009C2968 -- a slot holding an
// address, read and called, with the context's +0x14 as its first argument.
//
// A position that survives goes through 0x00830260, lands back in entry+0x04,
// and its sign decides what is written into bits 24..20 of entry+0x08: the
// five bits are replaced with the low byte of the sign, or with all ones when
// the position came out negative. The exchange is written as the original
// writes it -- the difference is masked and then xored back -- so nothing
// outside those five bits moves.
//
// 0x0082FF80 then restarts the voice. Only a negative answer that is not
// -9999 rolls everything back.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0082FE00, ours (audio/lookuprange.cpp).
using LookupFn = int(int id, int fallback, int allowRewrite);

// 0x00830260, ours (pastmarkersslots.cpp).
using StepFn = int(int position, int wanted, int carried, int flags);

// 0x0082FF80, ours (audio/lib22helpers4.cpp).
using RestartFn = int(void* voice);

// The slot at 0x009C2968, cdecl.
using ReportFn = void(void* owner, int position);

}  // namespace

void RestartVoiceEntry_830440(int index) {
    void* const context = Global<void*>(::nfs::audio::ActiveBankAddress());
    const int saved = At<int>(context, 0x1100);
    void* const entry =
        At<void*>(context, 0x40 + static_cast<unsigned>(index) * 4);

    if (At<short>(entry, 0x4) < 0) {
        return;
    }

    unsigned backup[0x50];
    ::nfs::CopyWords(backup, entry, 0x50);

    int wanted = At<short>(entry, 0x4);

    void* record = nullptr;
    {
        void* const table = At<void*>(context, 0x18);
        if (wanted >= 0 &&
            wanted <= static_cast<int>(At<unsigned short>(table, 0x12))) {
            const unsigned short step = static_cast<unsigned short*>(
                At<void*>(context, 0x1c))[wanted];
            record = static_cast<unsigned char*>(table) + step * 4;
        }
    }
    // The original reads through this pointer whether or not the branch above
    // produced one; the barrier stops GCC from proving the null path away.
    record = ::nfs::Opaque(record);

    const unsigned packed = At<unsigned>(entry, 0x8);
    int sign = (packed & 0x08000000u) != 0 ? 1 : -1;
    const int count = static_cast<int>(packed << 7) >> 27;

    bool recompute = true;
    if (count > 0 && (At<unsigned char>(record, 0xc) & 2) != 0) {
        const int room =
            static_cast<int>((At<unsigned>(record, 0x4) >> 20) & 0xfu) *
            static_cast<int>(At<unsigned char>(record, 0x7));
        if (count <= room) {
            sign = count;
            recompute = false;
        }
    }

    if (recompute) {
        wanted = ::nfs::Named<LookupFn>(&::nfs::audio::LookupRange_82fe00)(
            wanted, static_cast<int>(At<unsigned char>(entry, 0x1)), 1);

        ReportFn* const report = Global<ReportFn*>(NFS_AT(bss_009C2968));
        if (report != nullptr && wanted < 0) {
            report(At<void*>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x14), wanted);
        }
    }

    if (wanted >= 0) {
        wanted = ::nfs::Named<StepFn>(&::nfs::audio::StepPastMarkers_830260)(
            At<short>(entry, 0x4), wanted,
            static_cast<int>(At<unsigned char>(entry, 0x1)), 1);
    }

    At<short>(entry, 0x4) = static_cast<short>(wanted);

    const int narrowed =
        wanted < 0 ? -1 : static_cast<int>(static_cast<signed char>(sign));
    const unsigned current = At<unsigned>(entry, 0x8);
    const unsigned moved =
        ((static_cast<unsigned>(narrowed) << 20) ^ current) & 0x01f00000u;
    At<unsigned>(entry, 0x8) = current ^ moved;

    const int answer = ::nfs::Named<RestartFn>(&::nfs::audio::Restart_82ff80)(entry);
    if (answer < 0 && answer != -0x270f) {
        At<int>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x1100) = saved;
        ::nfs::CopyWords(entry, backup, 0x50);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00830440, nfs::audio::RestartVoiceEntry_830440);
NFS_DIAGNOSTIC_CODE(0x00830440, nfs::audio::RestartVoiceEntry_830440);
