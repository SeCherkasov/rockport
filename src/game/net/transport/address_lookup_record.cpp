#include "game/memory/allocation/heap.h"
#include "platform/imports.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/address_lookup_record.h"
#include "platform/clock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
void* NFS_STDCALL GetHostByName_8621b2(const char* name);

struct __attribute__((may_alias)) AddressLookupArguments {
    const char* volatile name;
    volatile int timeout;
};
static_assert(sizeof(AddressLookupArguments) == 8);
namespace {
template<class T> volatile T& Slot(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Cell(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
using ExchangeFn = unsigned NFS_STDCALL(void*, unsigned);
using CreateThreadFn = void* NFS_STDCALL(void*, unsigned, void*, void*, unsigned, unsigned*);
using CloseHandleFn = int NFS_STDCALL(void*);

// The accepted counted-free provider is source-void. Retain its physical EAX
// for native84B5D0 without declaring a new logical return contract for it.
unsigned __attribute__((naked, noipa)) FreeLookupReply(AddressLookupRecord*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $16,%%esp\n\t"
        "movl 8(%%ebp),%%eax\n\tmovl %%eax,(%%esp)\n\t"
        "call %P0\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: "i"(&::nfs::memory::HeapFree) : "memory");
}
}

AddressLookupRecord* __attribute__((naked)) AddressLookupRecord::Create(const char*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "leal 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&AddressLookupRecord::CreateBorrowed) : "memory");
}

AddressLookupRecord* AddressLookupRecord::CreateBorrowed(AddressLookupArguments* arguments) {
    if (arguments->timeout < 0) { return nullptr; }
    auto* const record = static_cast<AddressLookupRecord*>(::nfs::memory::AllocateNetworkBlock(0x5c));
    // Native84B665 captures this cell after allocation, before the zero run.
    const char* const name = arguments->name;
    ::nfs::ZeroWordsBlock(record, 0x17);
    record->poll = &AddressLookupRecord::Poll;
    record->release = &AddressLookupRecord::Release;
    const volatile signed char* const text = reinterpret_cast<const volatile signed char*>(name);
    if (HasNumericShape(text)) {
        record->ParseNumeric(text);
    } else {
        ::nfs::CopyWords(record->name, name, 0x10);
        reinterpret_cast<volatile signed char*>(record->name)[0x3f] = 0;
        record->StartWorker(const_cast<unsigned*>(reinterpret_cast<volatile unsigned*>(&arguments->timeout)));
    }
    return record;
}

bool AddressLookupRecord::HasNumericShape(const volatile signed char* text) {
    const volatile signed char* cursor = text;
    signed char letter = *cursor;
    if (letter == 0) { return *cursor == 0; }
    for (;;) {
        if (letter != '.' && (letter < '0' || letter > '9')) {
            return *cursor == 0;
        }
        letter = cursor[1];
        ++cursor;
        if (letter == 0) { return true; }
    }
}

void AddressLookupRecord::ParseNumeric(const volatile signed char* text) {
    const volatile signed char* cursor = text;
    for (unsigned taken = 0; taken < 4; ++taken) {
        unsigned value = 0;
        signed char letter = *cursor;
        while (letter >= '0' && letter <= '9') {
            value = value * 10u + (static_cast<unsigned char>(letter) & 0xfu);
            ++cursor;
            letter = *cursor;
        }
        const int end = *cursor;
        if (end != (taken >= 3 ? 0 : '.') || static_cast<int32_t>(value) > 255) {
            state = -2;
            address = 0;
            completed = 1;
            return;
        }
        const unsigned previous = address;
        address = (previous << 8) | value;
        state = 1;
        ++cursor;
    }
    completed = 1;
}

void AddressLookupRecord::StartWorker(unsigned* threadId) {
    void* const thread = Slot<CreateThreadFn*>(NFS_IMPORT_AT(CreateThread))(
        nullptr, 0, reinterpret_cast<void*>(&AddressLookupRecord::Resolve), this, 0, threadId);
    if (thread != nullptr) { Slot<CloseHandleFn*>(NFS_IMPORT_AT(CloseHandle))(thread); }
}

int AddressLookupRecord::Poll(AddressLookupRecord* record) { return record->state; }

unsigned AddressLookupRecord::Release(AddressLookupRecord* record) {
    const unsigned previous = Slot<ExchangeFn*>(NFS_IMPORT_AT(InterlockedExchange))(
        const_cast<unsigned*>(&record->completed), 1);
    if (previous == 0) { return previous; }
    return FreeLookupReply(record);
}

int AddressLookupRecord::Resolve(AddressLookupRecord* record) {
    void* const host = GetHostByName_8621b2(reinterpret_cast<const char*>(record->name));
    if (host != nullptr) {
        void* const list = Cell<void*>(host, 0xc);
        auto* const bytes = static_cast<const volatile unsigned char*>(Cell<void*>(list, 0));
        // Native84B607..612 reads all bytes before publishing state1.
        const unsigned byte2 = bytes[2];
        const unsigned byte0 = bytes[0];
        const unsigned byte1 = bytes[1];
        const unsigned byte3 = bytes[3];
        record->state = 1;
        record->address = (byte0 << 24) | (byte1 << 16) | (byte2 << 8) | byte3;
    } else {
        record->state = -1;
    }
    Release(record);
    return 0;
}

unsigned AddressLookupRecord::Wait(const char* name, int timeout) {
    AddressLookupRecord* const record = Create(name, timeout);
    if (record == nullptr) { return 0; }
    if (record->poll(record) == 0) {
        do {
            ::nfs::platform::SleepMilliseconds(10u);
        } while (record->poll(record) == 0);
    }
    const unsigned answer = record->address;
    record->release(record);
    return answer;
}

// Original856F70: timeout EAX, name ECX, no incoming stack words.
unsigned __attribute__((naked, noipa)) WaitAddressRegisters() {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tleal 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&AddressLookupRecord::Wait) : "memory");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084b5c0, nfs::net::AddressLookupRecord::Poll);
NFS_DIAGNOSTIC_CODE(0x0084b5c0, nfs::net::AddressLookupRecord::Poll);
NFS_BIND_CODE(0x0084b5d0, nfs::net::AddressLookupRecord::Release);
NFS_DIAGNOSTIC_CODE(0x0084b5d0, nfs::net::AddressLookupRecord::Release);
NFS_BIND_CODE(0x0084b5f0, nfs::net::AddressLookupRecord::Resolve);
NFS_DIAGNOSTIC_CODE(0x0084b5f0, nfs::net::AddressLookupRecord::Resolve);
NFS_BIND_CODE(0x0084b650, nfs::net::AddressLookupRecord::Create);
NFS_DIAGNOSTIC_CODE(0x0084b650, nfs::net::AddressLookupRecord::Create);
NFS_BIND_CODE(0x00856fc0, nfs::net::AddressLookupRecord::Create);
NFS_DIAGNOSTIC_CODE(0x00856fc0, nfs::net::AddressLookupRecord::Create);
NFS_BIND_CODE(0x00856f70, nfs::net::WaitAddressRegisters);
NFS_DIAGNOSTIC_CODE(0x00856f70, nfs::net::WaitAddressRegisters);
NFS_BIND_CODE(0x00856fd0, nfs::net::AddressLookupRecord::Wait);
NFS_DIAGNOSTIC_CODE(0x00856fd0, nfs::net::AddressLookupRecord::Wait);
