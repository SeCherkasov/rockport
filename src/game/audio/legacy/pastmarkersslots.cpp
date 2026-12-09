#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/banks/message_bank_run_history.h"
#include "game/audio/banks/message_bank_condition_evaluation.h"
#include "game/audio/banks/message_bank_row_state.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int LookupRange_82fe00(int id, int fallback, int allowRewrite);
int MapThroughPairs_82ff00(int index, int value);
int NFS_REGPARM3 ReadRowBit_83325a(void* descriptor, int unused_edx, void* owner, int index);
}  // namespace nfs::audio



// Batch 15, seventeenth file.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00830260 -- step a stream forward from one entry to the next, acting on
// every marker it walks past on the way.
//
// cdecl, bare `ret`, four stack arguments, and the answer is the entry it
// stopped at -- a signed word widened to an int, or -1.
//
// An entry is found by number: 0x0082FF00 turns the position into one, the
// count is the word at +0x12 of the header under the root at 0x009C2964, and
// the order at +0x1C says where in the header the entry itself lies. The first
// word of an entry is its kind, and a kind above zero is a real entry -- the
// walk stops there and answers it. The four kinds at or below zero are
// markers, and each is acted on and walked past:
//
//   0       the start of a bank: it is remembered at +0x60 of the bank, a
//           bank of the second sort re-rolls the running value through
//           0x00830D40, and the watcher at 0x009C2968 is told
//   -1      a change of key: the five bits at +0x8 of the bank are replaced
//           by five bits of the entry's own first word, but only once per
//           entry number, which is what the word at +0x6 of the bank keeps
//   -2      re-roll the running value and nothing else
//   -3      a jump: the name in the entry's +0x0C is looked up and started
//
// The bank is chosen once, by the five bits at +0x02 of the first entry, and
// the original does not choose it again as the walk goes on; that is kept.
// The running value passed onward is restored to the caller's on every step,
// so a re-roll lasts only until the next marker.
int StepPastMarkers_830260(int position, int wanted, int carried, int flags) {
    using FindFn = int(int, int);
    FindFn* const Find = ::nfs::Named<FindFn>(&::nfs::audio::MapThroughPairs_82ff00);
    using RollFn = int();
    RollFn* const Roll = ::nfs::CodeAt<RollFn>(0x00830d40u);

    if (wanted < 0) {
        return -1;
    }

    int entry = static_cast<short>(Find(position, wanted));
    if (entry < 0) {
        return -1;
    }

    void* root = Global<void*>(::nfs::audio::ActiveBankAddress());
    unsigned char* header = At<unsigned char*>(root, 0x18);
    if (entry > At<unsigned short>(header, 0x12)) {
        return -1;
    }

    unsigned char* at =
        header + At<unsigned short*>(root, 0x1c)[entry] * 4;
    if (at == nullptr) {
        return -1;
    }

    unsigned char* const bank =
        At<unsigned char*>(root, 0x40 + (at[2] & 0x1f) * 4);

    unsigned short kind = *reinterpret_cast<unsigned short*>(at);
    int running = carried;

    while (static_cast<short>(kind) <= 0) {
        if (flags == 0) {
            // The markers are only acted on when the caller asked for it; the
            // walk itself still happens.
        } else if (kind == 0) {
            At<unsigned char*>(bank, 0x60) = at;
            if ((*reinterpret_cast<unsigned*>(at + 4) & 0xe0000u) == 0x20000u) {
                running = Roll() & 0x7f;
            }
            using TellFn = void (int, int);
            TellFn* const Tell = Global<TellFn*>(NFS_AT(bss_009C2968));
            if (Tell != nullptr) {
                Tell(At<int>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x14), entry);
            }
        } else if (kind == 0xffff) {
            const unsigned first = *reinterpret_cast<unsigned*>(at);
            if ((first & 0xf8000000u) != 0 &&
                entry != At<short>(bank, 6)) {
                unsigned held = At<unsigned>(bank, 8);
                held ^= ((static_cast<int>(first) >> 12) ^
                         static_cast<int>(held)) &
                        0xf8000u;
                At<unsigned>(bank, 8) = held;
                At<short>(bank, 6) = static_cast<short>(entry);
            }
        } else if (kind == 0xfffe) {
            running = Roll() & 0x7f;
        } else if (kind == 0xfffd) {
            const unsigned name =
                *reinterpret_cast<unsigned*>(at + 0xc) & 0xffffffu;
            void* const found =
                AudioGroupRegistry::FindCommandInCurrentGroup(name, 0xffffffffu);
            if (found != nullptr) {
                void* const opened =
                    AudioGroupRegistry::CopyRecordToCurrentArena(found);
                if (opened != nullptr) {
                    AudioGroupRegistry::SubmitRecord(
                        At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x14) |
                            0xf0000000u,
                        opened);
                }
            }
        }

        using AdvanceFn = int(int, int, int);
        entry = ::nfs::Named<AdvanceFn>(&::nfs::audio::LookupRange_82fe00)(entry, running, flags);
        if (entry >= 0) {
            entry = static_cast<short>(Find(position, entry));
        }
        if (entry < 0) {
            using TellFn = void(int, int);
            TellFn* const Tell = Global<TellFn*>(NFS_AT(bss_009C2968));
            if (Tell != nullptr && flags != 0 && position >= 0) {
                Tell(At<int>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x14), entry);
            }
            return -1;
        }

        root = Global<void*>(::nfs::audio::ActiveBankAddress());
        header = At<unsigned char*>(root, 0x18);
        if (entry > At<unsigned short>(header, 0x12)) {
            return -1;
        }
        at = header + At<unsigned short*>(root, 0x1c)[entry] * 4;
        if (at == nullptr) {
            return -1;
        }
        kind = *reinterpret_cast<unsigned short*>(at);
        running = carried;
    }

    return static_cast<short>(Find(position, entry));
}

// ---------------------------------------------------------------------------
// 0x00833382 -- pick which of a handler's slots a message goes to, and give it
// to that slot.
//
// cdecl, bare `ret`, five stack arguments; the answer is how many slots took
// it. Condition evaluation uses the typed MessageBank API. Three remaining
// calls carry register operands: 0x0083300E takes the request in eax,
// 0x0083325A the handler in eax and its record in ecx. Their existing
// NFS_REGPARM3 boundaries remain unchanged. Run history uses its typed API.
//
// The message is refused outright when any of the handler's own conditions at
// +0x0C of the request fails against the mask table the caller passed. A slot
// is then tried in turn: it must pass 0x00833087, be inside the count at +0x05
// of the record, match the version at +0x06 of the handler unless that is
// 0xFFFF, and -- when the record is marked 0x80 at +0x04 -- have its bit set
// in the bitmap 0x00832634 answers.
//
// A slot that 0x008329BE scores above zero is not taken at once: the best of
// those is remembered and tried at the end, and only if nothing was taken
// outright. That is the whole point of the second pass at the bottom.
//
// A request that named 0xFE among its conditions is also told through
// 0x0083300E each time a slot takes it.
//
// NOTE (glued record): the entry for this address in the database runs to
// 0x00833562 and holds two bodies. This one ends at the `ret` at 0x0083354A;
// the next begins at 0x0083354B, which reads its own first argument at
// [esp+4]. Only the first is restored here.
int OfferToSlots_833382(void* sender, void* request, void* handler,
                        void* description, void* masks) {
    using VersionFn = int NFS_REGPARM3(void*, int, void*, int);

    int taken = 0;
    int best = -1;
    int bestScore = 0;
    int announce = 0;

    unsigned char* const record = static_cast<unsigned char*>(description);
    const int conditions = static_cast<signed char>(record[4]);
    if (conditions > 0) {
        const unsigned char* walk = record + 0xc;
        for (int i = 0; i < conditions; ++i) {
            if (*walk == 0xfe) {
                announce = 1;
                break;
            }
            walk += 8;
        }
    }

    const int which = At<short>(handler, 4);
    const unsigned tableAddress = ::nfs::audio::record_table_detail::TableState().slotAddress;
    unsigned char* const shape = *reinterpret_cast<unsigned char**>(
        tableAddress + static_cast<unsigned>(which) * 8u + 4u);

    const int slots = shape[5];
    void* const table = MessageBankLayout::HeaderEnd(shape);

    const int guards = shape[4] & 0x7f;
    if (guards > 0) {
        const unsigned char* walk = record + 0xc;
        for (int i = 0; i < guards; ++i) {
            const unsigned c = *walk;
            if (c != 0 && c != 0xff && c != 0xfe) {
                const unsigned needed = static_cast<unsigned*>(table)[i];
                if ((static_cast<unsigned*>(masks)[c] & needed) == 0) {
                    return taken;
                }
            }
            walk += 8;
        }
    }

    const int stride = guards + 2;
    unsigned char* slot = shape + 0xe;

    for (int i = 0; i < slots; ++i) {
        if (MessageBankConditionEvaluation::Evaluate(description, request,
                                                     static_cast<const unsigned*>(masks), slot) != 0) {
            if (i <= shape[5]) {
                int allowed = 1;
                bool refused = false;
                if (At<unsigned short>(handler, 6) != 0xffff) {
                    if (::nfs::Named<VersionFn>(&::nfs::audio::ReadRowBit_83325a)(handler, 0, shape,
                                                              i) == 0) {
                        refused = true;
                    }
                }
                if (!refused) {
                    if ((shape[4] & 0x80) != 0) {
                        const int word = i / 8;
                        const int bit = i % 8;
                        unsigned char* const bitmap =
                            MessageBankLayout::RowBase(shape);
                        allowed = bitmap[word + 1] &
                                  static_cast<unsigned char>(1 << bit);
                    }
                    if (allowed != 0) {
                        const int score =
                            MessageBankRowState::FindRecent(shape, static_cast<unsigned>(i));
                        if (score > 0) {
                            if (score > bestScore) {
                                bestScore = score;
                                best = i;
                            }
                        } else {
                            if (MessageBankRunHistory::Append(sender, static_cast<unsigned>(i)) != 0) {
                                ++taken;
                            }
                            if (announce != 0) {
                                MessageBankLayout::ApplyTaggedFlags(
                                    description, request, slot);
                            }
                        }
                    }
                }
            }
        }
        slot += stride;
    }

    if (taken == 0 && best != -1) {
        if (MessageBankRunHistory::Append(sender, static_cast<unsigned>(best)) != 0) {
            taken = 1;
        }
        if (announce != 0) {
            MessageBankLayout::ApplyTaggedFlags(description, request,
                                               shape + 0xe + stride * best);
        }
    }

    return taken;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00830260, nfs::audio::StepPastMarkers_830260);
NFS_DIAGNOSTIC_CODE(0x00830260, nfs::audio::StepPastMarkers_830260);
NFS_BIND_CODE(0x00833382, nfs::audio::OfferToSlots_833382);
NFS_DIAGNOSTIC_CODE(0x00833382, nfs::audio::OfferToSlots_833382);
