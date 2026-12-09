#include "game/save/storage.h"
#include "game/save/requests.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
void NFS_THISCALL Submit_7f5da9(void*, const unsigned*);
void NFS_THISCALL Reset_7f4869(void*, unsigned);
void NFS_THISCALL Report_7f66a8(void*, int, int, void*);
}

namespace nfs::save {
struct __attribute__((may_alias)) StorageNotificationFrame {
    unsigned eax, ecx, edx;
};
static_assert(sizeof(StorageNotificationFrame) == 12);
static_assert(offsetof(StorageNotificationFrame, ecx) == 4);
static_assert(offsetof(StorageNotificationFrame, edx) == 8);

namespace {
template <class T>
volatile T& Cell(const void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        reinterpret_cast<unsigned>(base) + offset);
}

// These are two overlapping borrowed views, not copied command records.
class CommandQueryView {
public:
    explicit CommandQueryView(const void* words) : words_(words) {}
    unsigned Unknown08() const { return Cell<unsigned>(words_, 8); }
    unsigned Selector() const { return Cell<unsigned>(words_, 12); }
    const void* SelectorCell() const {
        return reinterpret_cast<const void*>(reinterpret_cast<unsigned>(words_) + 12u);
    }
private:
    const void* words_;
};
class OwnerCommandView {
public:
    explicit OwnerCommandView(const void* words) : words_(words) {}
    unsigned Count() const { return Cell<unsigned>(words_, 8); }
    unsigned PairWord(unsigned index) const {
        return Cell<unsigned>(words_, 16u + index * 8u);
    }
private:
    const void* words_;
};

// Only these bridges carry the undocumented native volatile-register results.
__attribute__((naked, noinline)) void ReleaseCallback(
        void*, StorageNotificationFrame*) {
    asm volatile("push %%ebx\n\tmov 12(%%esp),%%ebx\n\t"
        "mov 8(%%esp),%%ecx\n\tmov (%%ecx),%%eax\n\tmov 8(%%ebx),%%edx\n\t"
        "call *4(%%eax)\n\tmov %%eax,(%%ebx)\n\tmov %%ecx,4(%%ebx)\n\t"
        "mov %%edx,8(%%ebx)\n\tpop %%ebx\n\tret" ::: "memory");
}
__attribute__((naked, noinline)) void SubmitCallback(
        void*, const void*, void*, StorageNotificationFrame*) {
    asm volatile("push %%ebx\n\tpush %%esi\n\tmov 24(%%esp),%%ebx\n\t"
        "mov 16(%%esp),%%esi\n\tmov 12(%%esp),%%ecx\n\tmov (%%ecx),%%eax\n\t"
        "mov 20(%%esp),%%edx\n\tpush %%edx\n\tpush 8(%%esi)\n\tpush 4(%%esi)\n\t"
        "call *(%%eax)\n\tmov %%eax,(%%ebx)\n\tmov %%ecx,4(%%ebx)\n\t"
        "mov %%edx,8(%%ebx)\n\tpop %%esi\n\tpop %%ebx\n\tret" ::: "memory");
}
__attribute__((naked, noinline)) void CompleteCallback(
        SaveRequestQueue*, void*, StorageNotificationFrame*) {
    asm volatile("push %%ebx\n\tmov 16(%%esp),%%ebx\n\t"
        "mov 8(%%esp),%%ecx\n\tmov 12(%%esp),%%eax\n\tmov 8(%%ebx),%%edx\n\t"
        "push %%eax\n\tpush $0\n\tpush $0\n\tcall %P0\n\t"
        "mov %%eax,(%%ebx)\n\tmov %%ecx,4(%%ebx)\n\tmov %%edx,8(%%ebx)\n\t"
        "pop %%ebx\n\tret" :: "i"(&net::Report_7f66a8) : "memory");
}
__attribute__((naked, noinline)) void SubmitNativeFrame(
        SaveStorageBackend*, const void*, StorageNotificationFrame*) {
    asm volatile("push %%ebx\n\tmov 16(%%esp),%%ebx\n\tmov 8(%%esp),%%ecx\n\t"
        "push 12(%%esp)\n\tmov (%%ebx),%%eax\n\tmov 8(%%ebx),%%edx\n\t"
        "call %P0\n\tmov %%eax,(%%ebx)\n\tmov %%ecx,4(%%ebx)\n\t"
        "mov %%edx,8(%%ebx)\n\tpop %%ebx\n\tret"
        :: "i"(&net::Submit_7f5da9) : "memory");
}
}  // namespace

void SaveStorageBackend::ReleaseOwnerBorrowed(StorageNotificationFrame* registers) {
    auto* const self = this;
    if (Cell<unsigned char>(self, offsetof(SaveStorageBackend, ownerHeld)) == 0)
        return;
    void* const held = Cell<void*>(self, offsetof(SaveStorageBackend, callbackOwner));
    ReleaseCallback(held, registers);
    Cell<unsigned char>(self, offsetof(SaveStorageBackend, ownerHeld)) = 0;
}

void SaveStorageBackend::CompleteSignalBorrowed(
        void* scratch, StorageNotificationFrame* registers) {
    auto* const self = this;
    Cell<int>(self, offsetof(SaveStorageBackend, outcome)) = 0;
    Cell<int>(self, offsetof(SaveStorageBackend, code)) = 0;
    Cell<int>(self, offsetof(SaveStorageBackend, operation)) = 0;
    Cell<unsigned>(scratch, 0) = 0x10000;
    self->ReleaseOwnerBorrowed(registers);
    auto* const queue = Cell<SaveRequestQueue*>(self, offsetof(SaveStorageBackend, requests));
    CompleteCallback(queue, scratch, registers);
}

void SaveStorageBackend::SubmitCommandBorrowed(
        const void* command, void* scratch, StorageNotificationFrame* registers) {
    auto* const self = this;
    const OwnerCommandView request(command);
    Cell<int>(self, offsetof(SaveStorageBackend, deviceAnswer)) = 0;
    const unsigned count = request.Count();
    registers->eax = count;
    for (unsigned index = 0; index < count; ++index) {
        Cell<unsigned>(scratch, index * 4u) = request.PairWord(index);
        registers->edx = reinterpret_cast<unsigned>(command) + 16u + (index + 1u) * 8u;
    }
    registers->ecx = reinterpret_cast<unsigned>(self);
    self->ReleaseOwnerBorrowed(registers);
    void* const held = Cell<void*>(self, offsetof(SaveStorageBackend, callbackOwner));
    // The callback bridge rereads count and unknown04 after Release.
    SubmitCallback(held, command, scratch, registers);
    Cell<unsigned char>(self, offsetof(SaveStorageBackend, ownerHeld)) = 1;
}

void SaveRequestQueue::QueryCommandFlagsBorrowed(
        const void* volatile* commandCell, StorageNotificationFrame* registers) {
    auto* const self = this;
    const unsigned mode = Cell<unsigned>(self, offsetof(SaveRequestQueue, mode));
    const CommandQueryView request(*commandCell);
    unsigned flags = 0;
    if (mode == 2) flags = request.Unknown08() == 9 ? 0xc000u : 0x4000u;
    const unsigned stamp = request.Selector();
    Cell<unsigned>(self, offsetof(SaveRequestQueue, unk_114)) = stamp;
    registers->eax = flags;
    registers->edx = stamp;
}

void SaveStorageBackend::QueryDeviceStateBorrowed(
        const void* volatile* commandCell, StorageNotificationFrame* registers) {
    auto* const self = this;
    unsigned state = Cell<unsigned>(self, offsetof(SaveStorageBackend, deviceFlags));
    if (Cell<unsigned char>(self, offsetof(SaveStorageBackend, autosave)) != 0)
        state |= 0x500u;
    auto* const queue = Cell<SaveRequestQueue*>(self, offsetof(SaveStorageBackend, requests));
    unsigned stamp;
    state |= queue->QueryCommandFlags(*commandCell, stamp);
    registers->edx = stamp;
    const unsigned suppressed = Cell<unsigned>(self, offsetof(SaveStorageBackend, suppressedFlags));
    if (suppressed != 0) state &= ~suppressed;
    // The queue's stamp store can alias the original incoming pointer cell.
    const CommandQueryView request(*commandCell);
    const unsigned which = request.Selector() - 7u;
    registers->ecx = reinterpret_cast<unsigned>(request.SelectorCell());
    unsigned eax = (which & 0xffffff00u) | 1u;
    unsigned answer = 0;
    if (which < 8) {
        static constexpr unsigned bits[8] = {8, 10, 11, 14, 15, 16, 18, 19};
        const unsigned shifted = state >> bits[which];
        eax = (shifted & 0xffffff00u) | ((~shifted) & 1u);
        answer = which == 0 || which == 5 ? 2u : 1u;
    }
    registers->eax = eax;
    if ((eax & 0xffu) != 0) {
        SubmitNativeFrame(self, request.SelectorCell(), registers);
    } else if (answer != 0) {
        Cell<int>(self, offsetof(SaveStorageBackend, deviceAnswer)) = static_cast<int>(answer);
    }
}

void SaveStorageBackend::BeginMeasure(unsigned /*unused*/) {
    Cell<int>(this, offsetof(SaveStorageBackend, operation)) = 1;
}
void SaveStorageBackend::ReleaseOwner() {
    StorageNotificationFrame registers{0, reinterpret_cast<unsigned>(this), 0};
    ReleaseOwnerBorrowed(&registers);
}
void SaveStorageBackend::CompleteSignal() {
    // The compatibility front owns the physical three-word native scratch.
    net::Reset_7f4869(this, 0);
}
void SaveStorageBackend::SubmitCommand(const void* command) {
    StorageNotificationFrame registers{0, reinterpret_cast<unsigned>(this), 0};
    SubmitNativeFrame(this, command, &registers);
}
void SaveStorageBackend::QueryDeviceState(const void* command) {
    const void* volatile physicalCommand = command;
    StorageNotificationFrame registers{0, reinterpret_cast<unsigned>(this), 0};
    QueryDeviceStateBorrowed(&physicalCommand, &registers);
}
unsigned SaveRequestQueue::QueryCommandFlags(const void* command, unsigned& stamp) {
    const void* volatile physicalCommand = command;
    StorageNotificationFrame registers{0, reinterpret_cast<unsigned>(this), 0};
    QueryCommandFlagsBorrowed(&physicalCommand, &registers);
    stamp = registers.edx;
    return registers.eax;
}
struct StorageNotificationEntries {
    __attribute__((used, noinline)) static void Begin(SaveStorageBackend* self) {
        self->BeginMeasure(0);
    }
    __attribute__((used, noinline)) static void Release(
            SaveStorageBackend* self, StorageNotificationFrame* frame) {
        self->ReleaseOwnerBorrowed(frame);
    }
    __attribute__((used, noinline)) static void Complete(
            SaveStorageBackend* self, void* scratch, StorageNotificationFrame* frame) {
        self->CompleteSignalBorrowed(scratch, frame);
    }
    __attribute__((used, noinline)) static void Submit(
            SaveStorageBackend* self, const void* command, void* scratch,
            StorageNotificationFrame* frame) {
        self->SubmitCommandBorrowed(command, scratch, frame);
    }
    __attribute__((used, noinline)) static void Query(
            SaveStorageBackend* self, const void* volatile* commandCell,
            StorageNotificationFrame* frame) {
        self->QueryDeviceStateBorrowed(commandCell, frame);
    }
    __attribute__((used, noinline)) static void QueueFlags(
            SaveRequestQueue* self, const void* volatile* commandCell,
            StorageNotificationFrame* frame) {
        self->QueryCommandFlagsBorrowed(commandCell, frame);
    }
};
}  // namespace nfs::save

#define NOTIFICATION_CELLS_ENTRY(body) \
    asm volatile("push %%ebp\n\tmov %%esp,%%ebp\n\tpush %%ebx\n\tpush %%esi\n\tpush %%edi\n\t" \
        "push %%edx\n\tpush %%ecx\n\tpush %%eax\n\tmov %%esp,%%eax\n\tlea 8(%%ebp),%%edx\n\t" \
        "push %%eax\n\tpush %%edx\n\tpush %%ecx\n\tcall %P0\n\tlea 12(%%esp),%%esp\n\t" \
        "pop %%eax\n\tpop %%ecx\n\tpop %%edx\n\tpop %%edi\n\tpop %%esi\n\tpop %%ebx\n\tleave\n\tret $4" \
        :: "i"(&nfs::save::StorageNotificationEntries::body) : "memory")

namespace nfs::sweep11 {
__attribute__((naked, noinline)) void NFS_THISCALL SetFlag_f4821(void*, unsigned) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tpush %%eax\n\tpush 4(%%esp)\n\t"
        "call %P0\n\tlea 4(%%esp),%%esp\n\tpop %%eax\n\tpop %%ecx\n\tpop %%edx\n\tret $4"
        :: "i"(&save::StorageNotificationEntries::Begin) : "memory");
}
}
namespace nfs::video {
__attribute__((naked, noinline)) void NFS_THISCALL ReleaseHeld_7f5c07(void*) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tpush %%eax\n\tpush %%esp\n\tpush 8(%%esp)\n\t"
        "call %P0\n\tlea 8(%%esp),%%esp\n\tpop %%eax\n\tpop %%ecx\n\tpop %%edx\n\tret"
        :: "i"(&save::StorageNotificationEntries::Release) : "memory");
}
}
namespace nfs::net {
__attribute__((naked, noinline)) void NFS_THISCALL Reset_7f4869(void*, unsigned) {
    asm volatile("push %%ebp\n\tmov %%esp,%%ebp\n\tsub $12,%%esp\n\tpush %%esi\n\tpush %%edi\n\t"
        "push %%edx\n\tpush %%ecx\n\tpush %%eax\n\tmov %%esp,%%eax\n\tlea -12(%%ebp),%%edx\n\t"
        "push %%eax\n\tpush %%edx\n\tpush %%ecx\n\tcall %P0\n\tlea 12(%%esp),%%esp\n\t"
        "pop %%eax\n\tpop %%ecx\n\tpop %%edx\n\tpop %%edi\n\tpop %%esi\n\tleave\n\tret $4"
        :: "i"(&save::StorageNotificationEntries::Complete) : "memory");
}
__attribute__((naked, noinline)) void NFS_THISCALL Submit_7f5da9(void*, const unsigned*) {
    asm volatile("push %%ebp\n\tmov %%esp,%%ebp\n\tsub $16,%%esp\n\tpush %%esi\n\tpush %%edi\n\t"
        "push %%edx\n\tpush %%ecx\n\tpush %%eax\n\tmov %%esp,%%eax\n\tlea -16(%%ebp),%%edx\n\t"
        "push %%eax\n\tpush %%edx\n\tpush 8(%%ebp)\n\tpush %%ecx\n\tcall %P0\n\tlea 16(%%esp),%%esp\n\t"
        "pop %%eax\n\tpop %%ecx\n\tpop %%edx\n\tpop %%edi\n\tpop %%esi\n\tleave\n\tret $4"
        :: "i"(&save::StorageNotificationEntries::Submit) : "memory");
}
__attribute__((naked, noinline)) void NFS_THISCALL QueryDeviceBit_7f4b97(void*, void*) {
    NOTIFICATION_CELLS_ENTRY(Query);
}
}
namespace nfs::sweep53 {
__attribute__((naked, noinline)) int NFS_THISCALL BlockBudget_7f72e7(void*, const void*) {
    NOTIFICATION_CELLS_ENTRY(QueueFlags);
}
}
#undef NOTIFICATION_CELLS_ENTRY

NFS_BIND_CODE(0x007f4821, nfs::sweep11::SetFlag_f4821);
NFS_DIAGNOSTIC_CODE(0x007f4821, nfs::sweep11::SetFlag_f4821);
NFS_BIND_CODE(0x007f4869, nfs::net::Reset_7f4869);
NFS_DIAGNOSTIC_CODE(0x007f4869, nfs::net::Reset_7f4869);
NFS_BIND_CODE(0x007f4b97, nfs::net::QueryDeviceBit_7f4b97);
NFS_DIAGNOSTIC_CODE(0x007f4b97, nfs::net::QueryDeviceBit_7f4b97);
NFS_BIND_CODE(0x007f5da9, nfs::net::Submit_7f5da9);
NFS_DIAGNOSTIC_CODE(0x007f5da9, nfs::net::Submit_7f5da9);
NFS_BIND_CODE(0x007f5c07, nfs::video::ReleaseHeld_7f5c07);
NFS_DIAGNOSTIC_CODE(0x007f5c07, nfs::video::ReleaseHeld_7f5c07);
NFS_BIND_CODE(0x007f72e7, nfs::sweep53::BlockBudget_7f72e7);
NFS_DIAGNOSTIC_CODE(0x007f72e7, nfs::sweep53::BlockBudget_7f72e7);
