#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/original_data/presence_text_records.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/messages/record_text_formatter.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/link/reporting_runtime.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* HeapAlloc(unsigned bytes, unsigned flags); }
namespace nfs::sweep13 { void* GetSingleton_796d30(); }
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
unsigned NFS_THISCALL NameHash_591160(void*);
bool NFS_THISCALL Test_56f210(void*, void*);
}
namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::net { void* NFS_THISCALL FindRecordByName_78c2b0(void*, const char*); }

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias, aligned(1)));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned Read(const void* base, unsigned offset) {
    return Read(reinterpret_cast<unsigned>(base) + offset);
}
unsigned Byte(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(base) + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
bool Online() { return Signed(Read(Read(NFS_AT(bss_0091CF90)) + 0x19cu)) >= 2; }
void* Guard() { return reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)); }
volatile void* Counter() { return reinterpret_cast<volatile void*>(NFS_AT(lobbyRequestCounter)); }

void AllocateText(PersonaRecordCache::Storage* self) {
    auto* const fresh = static_cast<char*>(memory::HeapAlloc(0x84u, 8u));
    static_cast<volatile PersonaRecordCache::Storage*>(self)->field_230 = fresh;
    *static_cast<volatile char*>(fresh) = 0;
}

// The seven outgoing cells precede the global query and remain the request's
// actual packet. Both calls use the aligned packet without copying its cells.
unsigned __attribute__((naked, noipa)) PostStatusRequest(
    PersonaRecordCache::Storage*, const void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset ebp,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register ebp\n\tand $-16,%%esp\n\t"
        "sub $4,%%esp\n\tpush $0\n\tpush $0\n\tpush $0\n\tpush 8(%%ebp)\n\t"
        "push $%P[complete]\n\tpush 12(%%ebp)\n\tpush $0x61757869\n\t"
        "mov 16(%%ebp),%%eax\n\tcall %P[global]\n\tmov %%eax,%%ecx\n\tcall %P[post]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa esp,4\n\t.cfi_restore ebp\n\tret"
        : : [complete] "i"(&LobbyCore::CompletePendingRequest),
            [global] "i"(&LobbyCore::Global),
            [post] "i"(&PendingRequestList::AllocateAndLink) : "memory");
}

// Native passes the tuning DWORD with MOV/PUSH; do not load it through x87
// merely to transport the accepted provider's by-value float argument.
int __attribute__((naked, noipa)) PutFloatBits(char*, int, const char*, unsigned) {
    asm volatile("jmp %P[put]" : : [put] "i"(&ParameterTextEditor::PutFloat) : "memory");
}
} // namespace

unsigned NFS_THISCALL PersonaRecordCache::PostStatusText(Storage* self) {
    auto& fields = *static_cast<volatile Storage*>(self);
    char* const text = fields.field_230;
    if (text == nullptr) return 0u;
    ParameterTextEditor::PutInteger(text, 0x80,
        Text(NFS_AT(presenceVersionKey)), 0x14);

    alignas(4) unsigned char message[0x84];
    *static_cast<volatile unsigned char*>(message) = 0;
    void* destination = message + 1;
    unsigned words = 0x20u;
    unsigned zero = 0u;
    asm volatile("rep stosl" : "+D"(destination), "+c"(words), "+a"(zero) : : "memory");
    *reinterpret_cast<volatile Half*>(message + 0x81) = 0;
    *reinterpret_cast<volatile unsigned char*>(message + 0x83) = 0;
    const int reply = PutEscapedParameter(reinterpret_cast<char*>(message), 0x80,
        Text(NFS_AT(rdata_008B6E6C)), fields.field_230);
    return PostStatusRequest(self, message, Bits(reply));
}

void NFS_THISCALL PersonaRecordCache::FinishSessionChanges(void*) {
    if (!Online()) return;
    thread::SystemMutex::Lock(Guard());
    platform::InterlockedIncrement(Counter());
    auto* const self = static_cast<Storage*>(sweep13::GetSingleton_796d30());
    if (Online()) {
        auto& fields = *static_cast<volatile Storage*>(self);
        if (fields.field_230 == nullptr) AllocateText(self);
        ParameterTextEditor::PutInteger(fields.field_230, 0x80,
            Text(NFS_AT(rdata_008B6CAC, 8)), 0);
        PostStatusText(self);
    }
    platform::InterlockedDecrement(Counter());
    thread::SystemMutex::Unlock(Guard());
}

void NFS_THISCALL PersonaRecordCache::SetStatus(Storage* self, int value) {
    if (!Online()) return;
    const int incoming = *static_cast<const volatile int*>(&value);
    auto& fields = *static_cast<volatile Storage*>(self);
    if (fields.field_23c == Bits(incoming)) return;
    fields.field_23c = Bits(incoming);
    if (fields.field_230 == nullptr) AllocateText(self);
    // Allocation can replace either field. Native reads status before text.
    unsigned status = fields.field_23c;
    asm volatile("" : "+r"(status) : : "memory");
    char* const text = fields.field_230;
    ParameterTextEditor::PutInteger(text, 0x80,
        Text(NFS_AT(rdata_008B6CAC, 0x14)), Signed(status));
    PostStatusText(self);
}

struct PersonaRecordCache::CarPublication {
    Storage* owner;
    volatile int credit;
    attrib::CollectionHandle instance;
    static void Run(void* payload);
    static void Release(void* payload);
};

void PersonaRecordCache::CarPublication::Release(void* payload) {
    auto& state = *static_cast<CarPublication*>(payload);
    if (state.credit == 0) {
        state.credit = -1;
        attrib::HandleRelease(&state.instance);
    }
}

void PersonaRecordCache::CarPublication::Run(void* payload) {
    auto& state = *static_cast<CarPublication*>(payload);
    if (!Online()) return;
    thread::SystemMutex::Lock(Guard());
    platform::InterlockedIncrement(Counter());
    void* const current = frontend::RecordAt_56dbe0(
        reinterpret_cast<void*>(Read(NFS_AT(bss_0091CF90))), 0xb);
    const unsigned handle = Read(current, 0x10);
    auto& fields = *static_cast<volatile Storage*>(state.owner);
    if (fields.field_238 != handle) {
        char* built = fields.field_230;
        asm volatile("" : "+r"(built) : : "memory");
        fields.field_238 = handle;
        if (built == nullptr) AllocateText(state.owner);
        void* const database = reinterpret_cast<void*>(
            Read(reinterpret_cast<void*>(Read(NFS_AT(bss_0091CF90))), 0x10) + 0x414u);
        using Find = void* NFS_THISCALL(void*, unsigned);
        void* const car = CodeAt<Find>(0x0056ecc0u)(database, handle);
        const unsigned hash = frontend::NameHash_591160(car);
        ParameterTextEditor::PutInteger(fields.field_230, 0x80,
            Text(NFS_AT(rdata_008B6FC4, 0x18)), Signed(hash));
        attrib::CollectionHandle::BindPhysicsVehicle(&state.instance, Read(car, 8));
        unsigned custom = Byte(car, 0x10);
        asm volatile("" : "+r"(custom) : : "memory");
        state.credit = 0;
        if (custom != 0xffu) {
            void* const record = frontend::RecordAt_56f100(database, custom);
            frontend::Test_56f210(record, &state.instance);
        }
        unsigned tuning[3];
        tuning[0] = 0;
        tuning[1] = 0;
        tuning[2] = 0;
        using Blend = bool(void*, unsigned*);
        CodeAt<Blend>(0x0067c570u)(&state.instance, tuning);
        unsigned raw = *static_cast<const volatile unsigned*>(&tuning[0]);
        asm volatile("" : "+r"(raw) : : "memory");
        PutFloatBits(fields.field_230, 0x80, Text(NFS_AT(rdata_008B6FC4, 0x14)), raw);
        raw = *static_cast<const volatile unsigned*>(&tuning[1]);
        asm volatile("" : "+r"(raw) : : "memory");
        PutFloatBits(fields.field_230, 0x80, Text(NFS_AT(rdata_008B6FC4, 0x10)), raw);
        raw = *static_cast<const volatile unsigned*>(&tuning[2]);
        asm volatile("" : "+r"(raw) : : "memory");
        PutFloatBits(fields.field_230, 0x80, Text(NFS_AT(rdata_008B6FC4, 0xc)), raw);
        PostStatusText(state.owner);
        state.credit = -1;
        attrib::HandleRelease(&state.instance);
    }
    platform::InterlockedDecrement(Counter());
    thread::SystemMutex::Unlock(Guard());
}

void NFS_THISCALL PersonaRecordCache::PublishCarParameters(Storage* self) {
    CarPublication state;
    state.owner = self;
    state.credit = -1;
    platform::RunWithRuntimeCleanup(CarPublication::Run, CarPublication::Release, &state);
}

void PersonaRecordCache::PublishCeFieldIncoming(Storage* self, volatile unsigned* frame) {
    const bool online = Online();
    frame[0] = reinterpret_cast<unsigned>(self);
    if (!online) return;
    thread::SystemMutex::Lock(Guard());
    platform::InterlockedIncrement(Counter());
    auto& fields = *static_cast<volatile Storage*>(self);
    if (fields.field_230 == nullptr) AllocateText(self);

    const unsigned rosterAddress = reinterpret_cast<unsigned>(RosterOwnerPrefix::Instance()) + 8u;
    bool named = Read(rosterAddress) != ~0u && rosterAddress != 0u;
    if (named) {
        const char* const rosterName = Text(rosterAddress + 0x38u);
        void* const selectedOwner = reinterpret_cast<void*>(Read(NFS_AT(bss_0091CF90)) + 0x134u);
        const char* const selected = frontend::SelectedIdentityStorage(selectedOwner);
        named = str::Compare(selected, rosterName) == 0;
    }
    if (named) {
        void* const records = ReportingRuntime::Global();
        volatile unsigned* const slots = frame + 1;
        slots[0] = 0;
        int count = Signed(Read(rosterAddress + 0x16cu));
        asm volatile("" : "+r"(count) : : "memory");
        slots[1] = 0;
        slots[2] = 0;
        slots[3] = 0;
        slots[0] = 3;
        unsigned index = 1u;
        unsigned name = rosterAddress + 0x2a4u;
        const bool hasMembers = count > 1;
        while (Signed(index) < count) {
            void* const record = FindRecordByName_78c2b0(records, Text(name));
            const unsigned value = record == nullptr ? 0u : Read(record, 0x88);
            // The native index is unchecked; no four-slot clamp is added.
            *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(slots) + index * 4u) = value;
            count = Signed(Read(rosterAddress + 0x16cu));
            ++index;
            name += 0x8cu;
        }
        if (hasMembers) self = reinterpret_cast<Storage*>(frame[0]);
        RecordTextFormatter::Format(static_cast<volatile Storage*>(self)->field_230, 0x80,
            Signed(NFS_AT(rdata_008B6CAC, 0xc)),
            reinterpret_cast<const unsigned char*>(const_cast<unsigned*>(slots)),
            0x10, Text(NFS_AT(longListFilterFormat)));
    } else {
        ParameterTextEditor::Remove(fields.field_230, Text(NFS_AT(rdata_008B6CAC, 0xc)));
    }
    PostStatusText(self);
    platform::InterlockedDecrement(Counter());
    thread::SystemMutex::Unlock(Guard());
}

void NFS_THISCALL PersonaRecordCache::PublishCeField(Storage*) {
    // Preserve the unchecked CE scratch relative to the original return home:
    // saved receiver E-20, then four payload words E-16 through E-4.
    asm volatile("sub $20,%%esp\n\t.cfi_adjust_cfa_offset 20\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset ebp,-28\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register ebp\n\tand $-16,%%esp\n\t"
        "sub $8,%%esp\n\tlea 4(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
        "call %P[body]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa esp,24\n\t.cfi_restore ebp\n\tadd $20,%%esp\n\t"
        ".cfi_def_cfa_offset 4\n\tret"
        : : [body] "i"(&PublishCeFieldIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x007970b0, nfs::net::PersonaRecordCache::PostStatusText);
NFS_DIAGNOSTIC_CODE(0x007970b0, nfs::net::PersonaRecordCache::PostStatusText);
NFS_BIND_CODE(0x0079a0b0, nfs::net::PersonaRecordCache::FinishSessionChanges);
NFS_DIAGNOSTIC_CODE(0x0079a0b0, nfs::net::PersonaRecordCache::FinishSessionChanges);
NFS_BIND_CODE(0x00799df0, nfs::net::PersonaRecordCache::SetStatus);
NFS_DIAGNOSTIC_CODE(0x00799df0, nfs::net::PersonaRecordCache::SetStatus);
NFS_BIND_CODE(0x00799130, nfs::net::PersonaRecordCache::PublishCarParameters);
NFS_DIAGNOSTIC_CODE(0x00799130, nfs::net::PersonaRecordCache::PublishCarParameters);
NFS_BIND_CODE(0x0079d3f0, nfs::net::PersonaRecordCache::PublishCeField);
NFS_DIAGNOSTIC_CODE(0x0079d3f0, nfs::net::PersonaRecordCache::PublishCeField);
