#include "game/audio/speech/speech_event_list.h"
#include "game/audio/speech/speech_module.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/speech_controller.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "game/audio/banks/message_bank_record_binding.h"
#include "game/audio/banks/message_bank_registration.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned Audio_RegisterPursuitSpeechEvents();
unsigned Bind_6fdff0();
}  // namespace nfs::audio



// 0x006FF060, 621 bytes, cdecl, bare `ret` and no arguments -- the body reads
// no incoming frame slot and 0x0070D0F0, its only caller, pushes nothing. It
// answers nothing: eax at the exits holds whatever the last store left there.
//
// The speech banks are two, and each is a pointer at a fixed address with a
// flag beside it saying whether it exists at all:
//
//   0x008F8700 / 0x00992230 / 0x00992248 -- the pursuit bank and its "taken"
//   0x008F8704 / 0x0099222C / 0x0099224C -- the second bank and its "taken"
//
// 0x00992238 counts the entries both banks between them declare, 0x00992240
// holds the block the pointer array ends up in, and the byte at 0x0099223C is
// raised on every exit that reaches the tail.
//
// 0x008F86F8 is the audio gate; a zero there and the body does nothing at all
// (0x006FF067), and that exit is the one before `push ebx`.
//
// The phase word at 0x00992234 chooses among three paths. The chain of
// `dec eax` at 0x006FF072 reads one, two, three; one takes both banks, three
// takes the second bank only, and everything else -- two included -- drops
// straight to the tail.
//
// Taking a bank is the same six steps each time, and the original writes them
// out three times rather than calling a helper; so does this. The bank must
// exist, its vtable slot +0x40 must answer true, and its "taken" flag must
// still be clear. Then slot +0x18's answer is added to the entry count, slot
// +0x34's answer -- the mapped record -- goes to 0x0083104C, the events are
// registered (0x006FD6B0 for the pursuit bank, 0x006FDFF0 for the other),
// slots +0x38 and +0x3C are asked, and 0x00832CE2 gets them with +0x3C first:
// at 0x006FF0FD the +0x38 answer is pushed before the +0x3C answer is even
// computed, so the +0x3C answer is the one nearest the top of the stack.
// Finally the "taken" flag goes to one.
//
// Only the phase-one path can leave early (0x006FF209): a bank that exists but
// did not come out taken sends the body home without building the array. The
// phase-three path jumps to the tail unconditionally.
//
// The tail turns the entry count into bytes through 0x008326A8, takes that
// many from the audio pool at 0x00912840 under the name at 0x008B1CE4 --
// 'AUD:Speech Bank Ptrs' -- keeps the block at 0x00992240 and hands count and
// block to 0x008326B0. Then, on phase one, both banks are closed through
// vtable slot +0x08, and on phase three only the second one; any other phase
// closes nothing. The `cmp ecx,ebx` at 0x006FF251 sets flags nothing reads --
// the `call` two instructions later destroys them and the phase is compared
// again at 0x006FF278 -- and is not reproduced.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// The bank's own vtable. All thiscall, all with no stack words.
using ReadyFn = unsigned char NFS_THISCALL(void* self);   // +0x40
using CountFn = int NFS_THISCALL(void* self);             // +0x18
using RecordFn = void* NFS_THISCALL(void* self);          // +0x34
using TokenFn = int NFS_THISCALL(void* self);             // +0x38, +0x3C

// 0x006FD6B0, ours since audio/speechevents.cpp: cdecl, no arguments.
// 0x006FDFF0 is its counterpart for the second bank and is not ours yet.
using RegisterFn = unsigned();

// 0x008326A8 and 0x008326B0, ours since audio/csisrecords.cpp: cdecl.

const char* const kBlockName = reinterpret_cast<const char*>(NFS_AT(rdata_008B1CE4));

}  // namespace

void PublishSpeechBanks_6ff060() {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }

    const unsigned phase = ::nfs::audio::SpeechManagerPhase();

    if (phase == 1u) {
        if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) != 0u) {
            void* const bank = NFS_OBJ(bss_00992230);
            if (reinterpret_cast<ReadyFn*>(VtableOf(bank)[0x40 / 4])(bank) &&
                NFS_OBJ(bss_00992248) == 0u) {
                NFS_OBJ(bss_00992238) += static_cast<unsigned>(
                    reinterpret_cast<CountFn*>(VtableOf(bank)[0x18 / 4])(bank));
                MessageBankRecordBinding::Attach(
                    reinterpret_cast<RecordFn*>(
                        VtableOf(bank)[0x34 / 4])(bank));
                ::nfs::Named<RegisterFn>(&::nfs::audio::Audio_RegisterPursuitSpeechEvents)();
                const int carried =
                    reinterpret_cast<TokenFn*>(VtableOf(bank)[0x38 / 4])(bank);
                const int leading =
                    reinterpret_cast<TokenFn*>(VtableOf(bank)[0x3c / 4])(bank);
                MessageBankRegistration::Claim(
                    reinterpret_cast<void*>(static_cast<unsigned>(leading)),
                    static_cast<unsigned>(carried));
                NFS_OBJ(bss_00992248) = 1u;
            }
        }

        if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) != 0u) {
            void* const bank = NFS_OBJ(bss_0099222C);
            if (reinterpret_cast<ReadyFn*>(VtableOf(bank)[0x40 / 4])(bank) &&
                NFS_OBJ(bss_0099224C) == 0u) {
                NFS_OBJ(bss_00992238) += static_cast<unsigned>(
                    reinterpret_cast<CountFn*>(VtableOf(bank)[0x18 / 4])(bank));
                MessageBankRecordBinding::Attach(
                    reinterpret_cast<RecordFn*>(
                        VtableOf(bank)[0x34 / 4])(bank));
                ::nfs::Named<RegisterFn>(&::nfs::audio::Bind_6fdff0)();
                const int carried =
                    reinterpret_cast<TokenFn*>(VtableOf(bank)[0x38 / 4])(bank);
                const int leading =
                    reinterpret_cast<TokenFn*>(VtableOf(bank)[0x3c / 4])(bank);
                MessageBankRegistration::Claim(
                    reinterpret_cast<void*>(static_cast<unsigned>(leading)),
                    static_cast<unsigned>(carried));
                NFS_OBJ(bss_0099224C) = 1u;
            }
        }

        // 0x006FF209: a bank that is there but did not come out taken ends
        // the body without the array being built.
        if (NFS_OBJ(bss_00992230) != nullptr &&
            NFS_OBJ(bss_00992248) == 0u) {
            return;
        }
        if (NFS_OBJ(bss_0099222C) != nullptr &&
            NFS_OBJ(bss_0099224C) == 0u) {
            return;
        }
    } else if (phase == 3u) {
        if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) != 0u) {
            void* const bank = NFS_OBJ(bss_0099222C);
            if (reinterpret_cast<ReadyFn*>(VtableOf(bank)[0x40 / 4])(bank) &&
                NFS_OBJ(bss_0099224C) == 0u) {
                NFS_OBJ(bss_00992238) += static_cast<unsigned>(
                    reinterpret_cast<CountFn*>(VtableOf(bank)[0x18 / 4])(bank));
                MessageBankRecordBinding::Attach(
                    reinterpret_cast<RecordFn*>(
                        VtableOf(bank)[0x34 / 4])(bank));
                ::nfs::Named<RegisterFn>(&::nfs::audio::Bind_6fdff0)();
                const int carried =
                    reinterpret_cast<TokenFn*>(VtableOf(bank)[0x38 / 4])(bank);
                const int leading =
                    reinterpret_cast<TokenFn*>(VtableOf(bank)[0x3c / 4])(bank);
                MessageBankRegistration::Claim(
                    reinterpret_cast<void*>(static_cast<unsigned>(leading)),
                    static_cast<unsigned>(carried));
                NFS_OBJ(bss_0099224C) = 1u;
            }
        }
    }

    const unsigned bytes =
        MessageBankRecordTable::BytesFor(NFS_OBJ(bss_00992238));
    void* const block = AudioAlloc(reinterpret_cast<AudioPool*>(kPool), bytes,
                                   kBlockName, 0u);
    NFS_OBJ(bss_00992240) = block;
    MessageBankRecordTable::SetStorage(
        static_cast<int>(NFS_OBJ(bss_00992238)), block);

    const unsigned closing = ::nfs::audio::SpeechManagerPhase();
    if (closing == 1u) {
        if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) != 0u) {
            void* const bank = NFS_OBJ(bss_00992230);
            static_cast<SpeechController*>(bank)->LoadBanks();
        }
        if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) != 0u) {
            void* const bank = NFS_OBJ(bss_0099222C);
            static_cast<SpeechModule*>(bank)->LoadBanks();
        }
    } else if (closing == 3u) {
        if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) != 0u) {
            void* const bank = NFS_OBJ(bss_0099222C);
            static_cast<SpeechModule*>(bank)->LoadBanks();
        }
    }

    Global<unsigned char>(NFS_AT(bss_0099223C)) = 1u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff060, nfs::audio::PublishSpeechBanks_6ff060);
NFS_DIAGNOSTIC_CODE(0x006ff060, nfs::audio::PublishSpeechBanks_6ff060);
