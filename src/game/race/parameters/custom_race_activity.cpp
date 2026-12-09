#include "game/race/status/race_publication.h"
#include "game/race/parameters/custom_race.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
unsigned CountGameplayCollectionKeys_5e5330(unsigned collectionKey);
void* DefaultValuePtr(unsigned bytes);
}

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using OpponentCount = unsigned NFS_THISCALL(void*);
using ActivityWord = unsigned __attribute__((may_alias));
constexpr unsigned kOpponents = 0x5839fa1au;

unsigned AttributeWord(attrib::CollectionHandle* attributes,
                       unsigned key, unsigned index) {
    const void* value = attributes->ValuePointer(key, static_cast<int>(index));
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    return *static_cast<const unsigned*>(value);
}
}

// The paired values, cursor, roster, and constructor description reuse the
// native homes. In particular the description at +10 directly precedes the
// cursor at +14; callbacks receive these cells, never a copied description.
struct __attribute__((may_alias)) CustomRace::ActivityCreationFrame {
    unsigned savedRegisters[3];
    unsigned first;
    unsigned second;
    attrib::EntryCursor cursor;
    unsigned roster[16];
    unsigned unk_64[2];
    volatile int stage;

    volatile ActivityWord& Roster(unsigned index) {
        // Native imposes no sixteen-element clamp. Keep wrapped word indexing
        // rather than making the observed local array a new bound.
        const unsigned address = reinterpret_cast<unsigned>(this) + 0x24u + index * 4u;
        return *reinterpret_cast<volatile ActivityWord*>(address);
    }

    struct Operation {
        CustomRace* race;
        ActivityCreationFrame* frame;
        void* reply;
        bool completed;

        static void Run(void* payload) {
            auto& operation = *static_cast<Operation*>(payload);
            auto* const race = operation.race;
            auto* const live = static_cast<volatile CustomRace*>(race);
            auto& frame = *operation.frame;
            auto* const homes = static_cast<volatile ActivityCreationFrame*>(&frame);
            auto attributes = [live] { return live->params.attributes; };

            if (live->reversed != 0) {
                if (race->params.RecordBit()) {
                    const unsigned first = AttributeWord(attributes(), 0xfd945479u, 0);
                    attrib::CollectionHandle* const secondAttributes = attributes();
                    homes->first = first;
                    homes->second = AttributeWord(secondAttributes, 0x7c7cf20fu, 0);
                    attrib::CollectionHandle::WriteLocalWord<0xe43b2cccu>(
                        attributes(), &frame.first);
                    attrib::CollectionHandle::WriteLocalWord<0xb0a24adcu>(
                        attributes(), &frame.second);
                } else {
                    live->reversed = 0;
                }
            }
            // Refresh independently reloads the second pending vault and the
            // GameplayManager after the first loader callback.
            race->params.Refresh();
            unsigned present = CodeAt<OpponentCount>(0x005da0f0u)(attributes());
            const void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            const unsigned mode = *reinterpret_cast<const unsigned*>(
                static_cast<const unsigned char*>(status) + 0x1964);
            bool rebuild = false;
            if (mode != 2 && race->params.OverrideOpponents() != 0) {
                rebuild = true;
                present = 0;
            }
            if (live->opponentCount != present) {
                unsigned existing = 0;
                if (!rebuild) {
                    existing = CodeAt<OpponentCount>(0x005da0f0u)(attributes());
                    for (unsigned index = 0; index < existing; ++index)
                        frame.Roster(index) = AttributeWord(attributes(), kOpponents, index);
                }
                const unsigned wanted = live->opponentCount;
                if (wanted > existing) {
                    if (existing == 0) {
                        for (unsigned index = 0; index < wanted; ++index)
                            frame.Roster(index) = 0x9f3b88c5u;
                    } else {
                        const unsigned limit = live->opponentCount;
                        unsigned index = existing;
                        do {
                            const unsigned word = frame.Roster(index % existing);
                            frame.Roster(index) = word;
                            ++index;
                        } while (index < limit);
                    }
                }
                attributes()->AddAttribute(kOpponents, wanted);
                attrib::HandleFindCursor(attributes(), &frame.cursor, kOpponents);
                unsigned limit = live->opponentCount;
                frame.stage = 0;
                unsigned index = 0;
                if (limit != 0) {
                    do {
                        void* slot = homes->cursor.value;
                        const unsigned word = frame.Roster(index);
                        if (slot == nullptr) {
                            slot = frame.cursor.ValuePointer(static_cast<int>(index));
                        } else if (index != 0) {
                            slot = nullptr;
                        }
                        if (slot != nullptr) *static_cast<unsigned*>(slot) = word;
                        limit = live->opponentCount;
                        ++index;
                    } while (index < limit);
                }
                frame.stage = -1;
                frame.cursor.Release();
            }

            const unsigned index = live->unk_20;
            if (index != 0xffffffffu) {
                const unsigned key = index == 0 ? 0x3918e889u : 0xe4211f4fu;
                attributes()->AddAttribute(key, 1);
                attrib::HandleFindCursor(attributes(), &frame.cursor, key);
                void* slot = homes->cursor.value;
                frame.stage = index == 0 ? 1 : 2;
                if (slot == nullptr) slot = frame.cursor.ValuePointer(0);
                if (slot != nullptr) {
                    if (index == 0) *static_cast<unsigned char*>(slot) = 0;
                    else *static_cast<unsigned*>(slot) = index;
                }
                frame.stage = -1;
                frame.cursor.Release();
            }

            auto* const block = static_cast<GameplayActivity*>(
                memory::FastMem::Global().Allocate(sizeof(GameplayActivity), nullptr));
            homes->first = reinterpret_cast<unsigned>(block);
            frame.stage = 3;
            GameplayActivity* built = nullptr;
            if (block != nullptr) {
                homes->second = attributes()->Key();
                built = block->Initialize(&frame.second);
            }
            // Native snapshots the handle before publishing the new activity.
            attrib::CollectionHandle* const heldAttributes = attributes();
            frame.stage = -1;
            live->activity = built;
            const unsigned key = heldAttributes->Key();
            const unsigned keys = attrib::CountGameplayCollectionKeys_5e5330(key);
            void* const heldActivity = live->activity;
            void* const table = memory::runtime::Allocate(keys * 8u);
            auto* const bytes = static_cast<unsigned char*>(heldActivity);
            *reinterpret_cast<volatile unsigned char*>(bytes + 0x18) |= 4u;
            *reinterpret_cast<void* volatile*>(bytes + 0x1c) = table;
            *reinterpret_cast<volatile unsigned short*>(bytes + 0x1a) = 0;
            operation.reply = table;
            operation.completed = true;
        }

        static void Unwind(void* payload) {
            auto& operation = *static_cast<Operation*>(payload);
            if (operation.completed) return;
            auto& frame = *operation.frame;
            const int stage = frame.stage;
            frame.stage = -1;
            if (stage >= 0 && stage <= 2) frame.cursor.Release();
            // State3 calls native placement-delete5DA920, whose entire body
            // is RET. The allocated FastMem block is not freed on this path.
        }
    };
};

void* CustomRace::CreateRaceActivityBorrowed(CustomRace* race,
                                            ActivityCreationFrame* frame) {
    static_assert(offsetof(ActivityCreationFrame, first) == 0x0c);
    static_assert(offsetof(ActivityCreationFrame, second) == 0x10);
    static_assert(offsetof(ActivityCreationFrame, cursor) == 0x14);
    static_assert(offsetof(ActivityCreationFrame, roster) == 0x24);
    static_assert(offsetof(ActivityCreationFrame, stage) == 0x6c);
    static_assert(sizeof(ActivityCreationFrame) == 0x70);
    frame->stage = -1;
    ActivityCreationFrame::Operation operation{race, frame, nullptr, false};
    platform::RunWithRuntimeCleanup(ActivityCreationFrame::Operation::Run,
        ActivityCreationFrame::Operation::Unwind, &operation);
    return operation.reply;
}

void* __attribute__((naked, noipa)) NFS_THISCALL CustomRace::CreateRaceActivity(
    CustomRace*) {
    asm volatile("sub $0x64,%%esp\n\tpush %%ebx\n\tpush %%esi\n\tpush %%edi\n\t"
                 "mov %%esp,%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "add $8,%%esp\n\tpop %%edi\n\tpop %%esi\n\tpop %%ebx\n\t"
                 "add $0x64,%%esp\n\tret"
                 :: "i"(&CustomRace::CreateRaceActivityBorrowed));
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005fd370, nfs::race::CustomRace::CreateRaceActivity);
NFS_DIAGNOSTIC_CODE(0x005fd370, nfs::race::CustomRace::CreateRaceActivity);
