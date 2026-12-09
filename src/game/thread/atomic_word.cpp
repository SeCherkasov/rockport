#include "game/thread/atomic_word.h"
#include "core/hook.h"

namespace nfs::thread {

int AtomicWord::ReadLocked() {
    // Native uses a locked read/modify/write, including when adding zero.
    return __atomic_fetch_add(&value, 0, __ATOMIC_SEQ_CST);
}
int AtomicWord::DecrementAndRead() { return __atomic_sub_fetch(&value, 1, __ATOMIC_SEQ_CST); }
int AtomicWord::IncrementAndRead() { return __atomic_add_fetch(&value, 1, __ATOMIC_SEQ_CST); }

int AtomicWord::AddAndRead(const volatile int& amount) {
    const unsigned previous = static_cast<unsigned>(__atomic_fetch_add(&value, amount, __ATOMIC_SEQ_CST));
    // The native ADD rereads the incoming word after XADD; it can alias value.
    return __builtin_bit_cast(int, previous + static_cast<unsigned>(amount));
}
int AtomicWord::Exchange(int replacement) { return __atomic_exchange_n(&value, replacement, __ATOMIC_SEQ_CST); }
AtomicWord* AtomicWord::Store(int replacement) {
    // This one native operation is an ordinary word store, without LOCK/XCHG.
    *reinterpret_cast<volatile int*>(&value) = replacement;
    return this;
}
AtomicWord* AtomicWord::AssignAtomically(int replacement) {
    __atomic_exchange_n(&value, replacement, __ATOMIC_SEQ_CST);
    return this;
}
AtomicWord* AtomicWord::Add(int amount) {
    __atomic_fetch_add(&value, amount, __ATOMIC_SEQ_CST);
    return this;
}
AtomicWord* AtomicWord::Subtract(int amount) {
    __atomic_fetch_sub(&value, amount, __ATOMIC_SEQ_CST);
    return this;
}
AtomicWord* AtomicWord::Increment() { return Add(1); }
AtomicWord* AtomicWord::Decrement() { return Add(-1); }

int AtomicWord::CompareAndCheck(int replacement, const volatile int& expected) {
    int previous = expected;
    __atomic_compare_exchange_n(&value, &previous, replacement, false,
                               __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    // Native compares EAX with the actual incoming expected word after CMPXCHG.
    return previous == expected ? 1 : 0;
}

namespace {
int AddArguments(AtomicWord* word, const volatile int* arguments) {
    return word->AddAndRead(arguments[0]);
}
int CompareArguments(AtomicWord* word, const volatile int* arguments) {
    const int replacement = arguments[0];
    return word->CompareAndCheck(replacement, arguments[1]);
}

// These two operations reread a physical incoming cell after the atomic write.
// Borrow the original packet rather than copying its words into a C++ call.
__attribute__((naked, noipa)) int NFS_THISCALL AddAndReadEntry(AtomicWord*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&AddArguments) : "memory");
}
__attribute__((naked, noipa)) int NFS_THISCALL CompareEntry(AtomicWord*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&CompareArguments) : "memory");
}
int NFS_THISCALL ReadEntry(AtomicWord* self) { return self->ReadLocked(); }
int NFS_THISCALL DecrementAndReadEntry(AtomicWord* self) { return self->DecrementAndRead(); }
int NFS_THISCALL IncrementAndReadEntry(AtomicWord* self) { return self->IncrementAndRead(); }
int NFS_THISCALL ExchangeEntry(AtomicWord* self, int value) { return self->Exchange(value); }
AtomicWord* NFS_THISCALL StoreEntry(AtomicWord* self, int value) { return self->Store(value); }
AtomicWord* NFS_THISCALL AssignEntry(AtomicWord* self, int value) { return self->AssignAtomically(value); }
AtomicWord* NFS_THISCALL AddEntry(AtomicWord* self, int value) { return self->Add(value); }
AtomicWord* NFS_THISCALL SubtractEntry(AtomicWord* self, int value) { return self->Subtract(value); }
AtomicWord* NFS_THISCALL IncrementEntry(AtomicWord* self) { return self->Increment(); }
AtomicWord* NFS_THISCALL DecrementEntry(AtomicWord* self) { return self->Decrement(); }
}  // namespace
}  // namespace nfs::thread

NFS_BIND_CODE(0x00834d82, nfs::thread::ReadEntry);
NFS_DIAGNOSTIC_CODE(0x00834d82, nfs::thread::ReadEntry);
NFS_BIND_CODE(0x00834d89, nfs::thread::ExchangeEntry);
NFS_DIAGNOSTIC_CODE(0x00834d89, nfs::thread::ExchangeEntry);
NFS_BIND_CODE(0x00834d95, nfs::thread::DecrementAndReadEntry);
NFS_DIAGNOSTIC_CODE(0x00834d95, nfs::thread::DecrementAndReadEntry);
NFS_BIND_CODE(0x00834d9e, nfs::thread::AddAndReadEntry);
NFS_DIAGNOSTIC_CODE(0x00834d9e, nfs::thread::AddAndReadEntry);
NFS_BIND_CODE(0x00834fe9, nfs::thread::StoreEntry);
NFS_DIAGNOSTIC_CODE(0x00834fe9, nfs::thread::StoreEntry);
NFS_BIND_CODE(0x00834ff7, nfs::thread::ReadEntry);
NFS_DIAGNOSTIC_CODE(0x00834ff7, nfs::thread::ReadEntry);
NFS_BIND_CODE(0x00834ffe, nfs::thread::AssignEntry);
NFS_DIAGNOSTIC_CODE(0x00834ffe, nfs::thread::AssignEntry);
NFS_BIND_CODE(0x0083500c, nfs::thread::AddEntry);
NFS_DIAGNOSTIC_CODE(0x0083500c, nfs::thread::AddEntry);
NFS_BIND_CODE(0x0083501c, nfs::thread::SubtractEntry);
NFS_DIAGNOSTIC_CODE(0x0083501c, nfs::thread::SubtractEntry);
NFS_BIND_CODE(0x0083502e, nfs::thread::DecrementEntry);
NFS_DIAGNOSTIC_CODE(0x0083502e, nfs::thread::DecrementEntry);
NFS_BIND_CODE(0x008352ff, nfs::thread::CompareEntry);
NFS_DIAGNOSTIC_CODE(0x008352ff, nfs::thread::CompareEntry);
NFS_BIND_CODE(0x00835318, nfs::thread::IncrementAndReadEntry);
NFS_DIAGNOSTIC_CODE(0x00835318, nfs::thread::IncrementAndReadEntry);
NFS_BIND_CODE(0x008358ba, nfs::thread::IncrementEntry);
NFS_DIAGNOSTIC_CODE(0x008358ba, nfs::thread::IncrementEntry);
