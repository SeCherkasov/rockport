#include "game/race/status/race_publication.h"
#include "game/math/vectors/vector_constants.h"
#include "game/message/events/vector_event.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/online/onlineracer.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::race {
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long double NFS_THISCALL ReadOrSumColumn(void* self, int last, int column, bool accumulate);
void Send_7a1070(void* stream);
void SetDirectorValue_471b60(int id, unsigned value);
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::net {
unsigned AnyPending_78eba0();
}  // namespace nfs::net
namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self);
}  // namespace nfs::sweep09
namespace nfs::world {
void* NFS_THISCALL FindRacerInfo_754c30(void* self, void** found);
}  // namespace nfs::world



// 0x00754CF0, 736 bytes, thiscall, `ret 0xc` -- `this` in ecx (0x00754D0E,
// `mov ebp,ecx`) and three stack words. Two callers, 0x00754FD0 and
// 0x00755140, and neither reads eax after the call, so the body answers
// nothing.
//
// It packs a block of state into the bit stream object it builds on its own
// frame and hands the finished stream to 0x007A1070 when anything is waiting
// for it. The string it names on the way is 'CinemSlow' (0x008A1744).
//
// The subsystem is not proved. Of the eleven bodies it calls, ten are already
// ours, but eight of those still sit in unknown/ -- the bit-stream calls
// (0x0078F8A0, 0x0078A310, 0x0078EBA0 and 0x006227D0 among them),
// the column reader 0x005DC280 and the channel flag 0x004B9080 -- while one is
// nfs::net (0x0078A4B0), one nfs::frontend (0x005FAA20) and one the memory
// concentrator (0x00627400). No caller carries a name either. That is a tie,
// not a verdict, so the body stays in unknown/.
//
// The SEH frame -- `push 0xFFFFFFFF; push 0x00880EF2; fs:0`, unregistered at
// 0x00754FBF -- is not reproduced, and neither is its level slot at
// 0x00754F49. The module is built -fno-exceptions.
//
// The stream object stands at entry-0x418 and the frame reserves down to
// entry-0x41C, so it is 0x40C bytes from where it starts to where the frame
// ends; 0x0078F8A0 writes its own fields at +0x400, +0x404 and +0x408, which
// is what sets that floor.
//
// Three values go through the coprocessor before they are written: the blend
// at 0x00754DC3, the integer conversion at 0x00754DD2 and each column reading
// at 0x00754E9A. All three end in `fstp DWORD PTR [esp]`, so the original
// narrows them to a single word; the volatile slots here are what makes GCC do
// the same narrowing rather than keep the value wide on the register stack.
//
// The dead `mov DWORD PTR [esp+0x10],ecx` at 0x00754EC9 -- a scratch slot the
// original reuses and never reads back on that arm -- is not written out.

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

unsigned char* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

unsigned BitsOf(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}




// 0x00754C30: thiscall, `ret 0x4`, answers a record or nothing. The stack word
// is an out slot the original keeps on its own frame at entry-0x41C.
using PickFn = void* NFS_THISCALL(void* self, void** out);

// 0x005DDEC0, ours as nfs::sweep09::BlendByFlag_5ddec0: the answer stays wide
// on the register stack.
using BlendFn = long double NFS_THISCALL(void* self);

// 0x005FAA20, ours as nfs::frontend::RaceTypeId_5faa20.

// 0x005FBA00: thiscall, bare `ret`, no stack words. The original calls it
// again at the bottom of every turn rather than holding the count.
using CountFn = int NFS_THISCALL(void* self);

// 0x005DC280, ours as nfs::frontend::ReadOrSumColumn. The object is the global
// itself at 0x00754E86, not its field at +0x1968.
using ColumnFn = long double NFS_THISCALL(void* self, int last, int column,
                                          bool accumulate);

// 0x0078EBA0, ours as nfs::net::AnyPending_78eba0: no object, no
// arguments.
using AnyPendingFn = unsigned();

// 0x007A1070: a pair of tail jumps chosen by 0x009B4220, and the caller clears
// the one word itself at 0x00754F07 -- cdecl.
using FlushFn = void(void* stream);

// 0x00471B60: cdecl, two words, cleared together with the two calls that
// follow by the `add esp,0x18` at 0x00754F40. The second word is a bit
// pattern the original copies straight into a field at 0x00471BC5.
using PublishFn = void(int which, unsigned bits);


// 0x00627400, ours as nfs::memory::BumpAllocate.
using AllocFn = void*(unsigned size);

void WriteBits(void* stream, unsigned value, int count) {
    ::nfs::net::BitStreamRecord::Write(stream, value, count);
}

void WriteWord(void* stream, unsigned value) {
    ::nfs::net::BitStreamRecord::Write(stream, value, 32);
}

}  // namespace

void NFS_THISCALL OnlineRacer_Finish(void* self, unsigned char kind,
                                        unsigned char forced, int mode) {
    auto* const onlineRacer = static_cast<::nfs::frontend::OnlineRacer*>(self);
    alignas(8) unsigned char stream[0x40c];
    ::nfs::net::BitStreamRecord::Reset(stream);

    WriteBits(stream, onlineRacer->field_1148, 8);
    WriteBits(stream, kind, 8);

    // 0x00754D4A. Either the flag standing or the mode being 0x0B answers one.
    WriteBits(stream, (forced != 0 || mode == 0xb) ? 1u : 0u, 8);
    WriteBits(stream, static_cast<unsigned char>(mode), 8);

    ::nfs::net::BitStreamRecord::WriteCounted(stream, reinterpret_cast<const unsigned char*>(onlineRacer->field_122c.words), 0x20);

    void* picked = nullptr;
    void* const record = ::nfs::Named<PickFn>(&::nfs::world::FindRacerInfo_754c30)(self, &picked);
    if (record == nullptr) {
        // 0x00754EED. The width is already on the stack when the branch is
        // taken -- the original pushes it at 0x00754DA4, above the `je`.
        WriteBits(stream, 0u, 1);
    } else {
        WriteBits(stream, 1u, 1);

        volatile float blended = static_cast<float>(
            ::nfs::Named<BlendFn>(&::nfs::sweep09::BlendByFlag_5ddec0)(Byte(record, 0x14c)));
        const float narrowedBlend = blended;
        WriteWord(stream, BitsOf(narrowedBlend));

        volatile float counted = static_cast<float>(At<int>(record, 0x28));
        const float narrowedCount = counted;
        WriteWord(stream, BitsOf(narrowedCount));

        WriteWord(stream, At<unsigned>(record, 0x18));
        WriteWord(stream, At<unsigned>(record, 0xfc));
        WriteWord(stream, At<unsigned>(record, 0x100));
        WriteWord(stream, At<unsigned>(record, 0x108));
        WriteWord(stream, At<unsigned>(record, 0x124));
        WriteWord(stream, At<unsigned>(record, 0x128));
        WriteBits(stream, At<unsigned>(record, 0x114), 0x20);

        void* const session = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
        bool columns = false;
        if (session != nullptr) {
            columns = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(session)->RaceType()) == 1;
        }

        if (columns) {
            // 0x00754E6C. The global is read again here and once more at the
            // bottom of every turn, exactly as the original reads it.
            void* const opened =
                At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
            int index = 0;
            if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(opened)->LapCount()) > 0) {
                for (;;) {
                    volatile float reading =
                        static_cast<float>(::nfs::Named<ColumnFn>(&::nfs::frontend::ReadOrSumColumn)(
                            Global<void*>(::nfs::race::PublishedRaceStatus::Address()), index,
                            At<int>(record, 0xc), false));
                    const float narrowed = reading;
                    WriteWord(stream, BitsOf(narrowed));

                    ++index;
                    void* const again =
                        At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
                    if (index >= static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(again)->LapCount())) {
                        break;
                    }
                }
            }
        } else {
            // 0x00754EB9. Four pairs, the word at +0x12C..+0x138 written as a
            // float and the one at +0x13C..+0x148 as a plain thirty-two bits.
            for (unsigned step = 0; step < 4u; ++step) {
                WriteWord(stream, At<unsigned>(record, 0x12c + step * 4u));
                WriteBits(stream, At<unsigned>(record, 0x13c + step * 4u), 0x20);
            }
        }
    }

    if (::nfs::Named<AnyPendingFn>(&::nfs::net::AnyPending_78eba0)() != 0) {
        ::nfs::Named<FlushFn>(&::nfs::frontend::Send_7a1070)(stream);
    }

    // 0x00754F0A. The original compares before it stores, and stores only on a
    // mismatch.
    if (onlineRacer->field_1144 != 3) {
        onlineRacer->field_1144 = 3;
    }

    ::nfs::Named<PublishFn>(&::nfs::frontend::SetDirectorValue_471b60)(1, 0x3f400000u);
    ::nfs::audio::SoundChannelFlags::Apply(
        1, 0xf, reinterpret_cast<void*>(NFS_AT(rdata_008A1744)));

    void* const block = ::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x44u);
    if (block != nullptr) {
        // 0x00754F56. Four words read once and laid down three times over.
        const unsigned first = ::nfs::math::vectorConstants.zeroWords[0];
        const unsigned second = ::nfs::math::vectorConstants.zeroWords[1];
        const unsigned third = ::nfs::math::vectorConstants.zeroWords[2];
        const unsigned fourth = ::nfs::math::vectorConstants.zeroWords[3];

        static_cast<::nfs::message::VectorEvent*>(block)->Initialize({{
            first, second, third, fourth, first, second, third, fourth,
            first, second, third, fourth, 0u, 0u, 0x9fe1ee17u}});
    }

    NFS_OBJ(iceManagerStorage, .field_78) = 1u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00754cf0, nfs::frontend::OnlineRacer_Finish);
NFS_DIAGNOSTIC_CODE(0x00754cf0, nfs::frontend::OnlineRacer_Finish);
