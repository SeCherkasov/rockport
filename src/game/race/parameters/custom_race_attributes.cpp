#include "game/race/parameters/custom_race.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::race {

// The native three-word packet remains live across attribute creation and
// lookup: key is captured first, index and value pointer are read later.
struct __attribute__((may_alias)) CustomRace::AttributeArguments {
    unsigned key;
    const void* value;
    int index;

    struct Store {
        attrib::EntryCursor cursor;
        const volatile AttributeArguments* arguments;
        bool byte;
        unsigned reply;

        static void Write(void* payload) {
            auto& state = *static_cast<Store*>(payload);
            void* slot = state.cursor.value;
            const int index = state.arguments->index;
            if (slot != nullptr) {
                if (index != 0) slot = nullptr;
            } else {
                slot = state.cursor.ValuePointer(index);
            }
            if (slot != nullptr) {
                const void* const value = state.arguments->value;
                if (state.byte)
                    *static_cast<unsigned char*>(slot) =
                        *static_cast<const unsigned char*>(value);
                else
                    *static_cast<unsigned*>(slot) =
                        *static_cast<const unsigned*>(value);
            }
        }

        static void Release(void* payload) {
            auto& state = *static_cast<Store*>(payload);
            // Native 452BD0 leaves the cursor's handle in EAX. Release only
            // decrements its cursor count; it neither clears nor calls out.
            state.reply = reinterpret_cast<unsigned>(state.cursor.handle);
            state.cursor.Release();
        }
    };
};
unsigned CustomRace::StoreAttribute(
    CustomRace* race, const volatile AttributeArguments* arguments, bool byte) {
    static_assert(sizeof(AttributeArguments) == 12);
    static_assert(offsetof(AttributeArguments, key) == 0);
    static_assert(offsetof(AttributeArguments, value) == 4);
    static_assert(offsetof(AttributeArguments, index) == 8);
    const unsigned key = arguments->key;
    auto* const live = static_cast<volatile CustomRace*>(race);
    live->params.attributes->AddAttribute(key, 1);
    AttributeArguments::Store state;
    attrib::HandleFindCursor(live->params.attributes, &state.cursor, key);
    state.arguments = arguments;
    state.byte = byte;
    state.reply = 0;
    // Native arms the cursor cleanup only after lookup completes.
    platform::RunWithRuntimeCleanup(
        AttributeArguments::Store::Write, AttributeArguments::Store::Release,
        &state);
    return state.reply;
}

#define ATTRIBUTE_ENTRY(Name, Byte)                                           \
    unsigned __attribute__((naked)) NFS_THISCALL CustomRace::Name(             \
        CustomRace*, unsigned, const Byte*, int) {                            \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %1\n\tpush %%eax\n\t"       \
                     "push %%ecx\n\tcall %P0\n\tadd $12,%%esp\n\tret $12" \
                     :: "i"(&CustomRace::StoreAttribute),                    \
                        "i"(sizeof(Byte) == 1));                             \
    }
ATTRIBUTE_ENTRY(SetWordAttribute, unsigned)
ATTRIBUTE_ENTRY(SetByteAttribute, unsigned char)
#undef ATTRIBUTE_ENTRY

#define SETTING_ENTRY(Name, Hash, Store)                                      \
    unsigned __attribute__((naked)) NFS_THISCALL CustomRace::Name(             \
        CustomRace*, unsigned) {                                            \
        asm volatile("push $0\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\t"     \
                     "push %1\n\tcall %P0\n\tret $4"                       \
                     :: "i"(&CustomRace::Store), "i"(Hash));                \
    }
SETTING_ENTRY(SetLapCount, 0x0ebdc165u, SetWordAttribute)
SETTING_ENTRY(SetCatchUpEnabled, 0x10db04e6u, SetByteAttribute)
SETTING_ENTRY(SetCopsEnabled, 0x3918e889u, SetByteAttribute)
#undef SETTING_ENTRY

unsigned __attribute__((naked)) NFS_THISCALL CustomRace::SetKnockoutsPerLap(
    CustomRace*, unsigned char, unsigned) {
    // Store from the actual public count word, including the disabled write.
    asm volatile("cmpb $0,4(%%esp)\n\tjne 1f\n\tmovl $0,8(%%esp)\n\t"
                 "1:\n\tpush $0\n\tlea 12(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push $0x181462da\n\tcall %P0\n\tret $8"
                 :: "i"(&CustomRace::SetWordAttribute));
}

unsigned __attribute__((naked)) NFS_THISCALL CustomRace::SetTrafficDensity(
    CustomRace*, int) {
    asm volatile("mov 4(%%esp),%%eax\n\ttest %%eax,%%eax\n\tjge 1f\n\t"
                 "movl $0,4(%%esp)\n\tjmp 2f\n\t1:\n\tcmp $100,%%eax\n\t"
                 "jle 2f\n\tmovl $100,4(%%esp)\n\t2:\n\tpush $0\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\tpush $0xc64bc341\n\t"
                 "call %P0\n\tret $4" :: "i"(&CustomRace::SetWordAttribute));
}

unsigned __attribute__((naked)) NFS_THISCALL CustomRace::SetDifficulty(
    CustomRace*, int) {
    asm volatile("mov 4(%%esp),%%eax\n\tcmp $0,%%eax\n\tje 1f\n\t"
                 "cmp $1,%%eax\n\tje 2f\n\tcmp $2,%%eax\n\tje 3f\n\t"
                 "xor %%eax,%%eax\n\tjmp 4f\n\t1:\n\tmov $0x21,%%eax\n\t"
                 "jmp 4f\n\t2:\n\tmov $0x42,%%eax\n\tjmp 4f\n\t"
                 "3:\n\tmov $0x64,%%eax\n\t4:\n\tmov %%eax,4(%%esp)\n\t"
                 "push $0\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push $0x88a7e3be\n\tcall %P0\n\tret $4"
                 :: "i"(&CustomRace::SetWordAttribute));
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e74c0, nfs::race::CustomRace::SetWordAttribute);
NFS_DIAGNOSTIC_CODE(0x005e74c0, nfs::race::CustomRace::SetWordAttribute);
NFS_BIND_CODE(0x005e9a10, nfs::race::CustomRace::SetKnockoutsPerLap);
NFS_DIAGNOSTIC_CODE(0x005e9a10, nfs::race::CustomRace::SetKnockoutsPerLap);
NFS_BIND_CODE(0x005e75e0, nfs::race::CustomRace::SetByteAttribute);
NFS_DIAGNOSTIC_CODE(0x005e75e0, nfs::race::CustomRace::SetByteAttribute);
NFS_BIND_CODE(0x005e9a70, nfs::race::CustomRace::SetLapCount);
NFS_DIAGNOSTIC_CODE(0x005e9a70, nfs::race::CustomRace::SetLapCount);
NFS_BIND_CODE(0x005e9a90, nfs::race::CustomRace::SetTrafficDensity);
NFS_DIAGNOSTIC_CODE(0x005e9a90, nfs::race::CustomRace::SetTrafficDensity);
NFS_BIND_CODE(0x005e9ae0, nfs::race::CustomRace::SetDifficulty);
NFS_DIAGNOSTIC_CODE(0x005e9ae0, nfs::race::CustomRace::SetDifficulty);
NFS_BIND_CODE(0x005e9b60, nfs::race::CustomRace::SetCatchUpEnabled);
NFS_DIAGNOSTIC_CODE(0x005e9b60, nfs::race::CustomRace::SetCatchUpEnabled);
NFS_BIND_CODE(0x005e9b80, nfs::race::CustomRace::SetCopsEnabled);
NFS_DIAGNOSTIC_CODE(0x005e9b80, nfs::race::CustomRace::SetCopsEnabled);
