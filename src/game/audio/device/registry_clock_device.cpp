#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/device/registry_clock_device.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
// Accepted library boundaries; their algorithms and signatures are unchanged.
void Record_862e25(unsigned value);
void Forget_862e47(void* key);

namespace {
template<class T> volatile T& LibraryCell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned long long ClockReply(unsigned quotient, unsigned shifted) {
    return static_cast<unsigned long long>(shifted) << 32 | quotient;
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned RegistryClockDevice::PublishActive(RegistryClockDevice* device, unsigned reply) {
    device->table = NFS_AT(rdata_008C5DE8, 0x10);
    return reply;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned RegistryClockDevice::FinishRetirement(RegistryClockDevice* device, unsigned reply) {
    device->table = NFS_AT(rdata_008C5DE8);
    return reply;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned RegistryClockDevice::PublishInstalled(RegistryClockDevice* device, unsigned reply) {
    // Registration finishes before the new instance becomes visible.
    LibraryCell<RegistryClockDevice*>(NFS_AT(bss_009C29AC)) = device;
    return reply;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned long long RegistryClockDevice::QuantizeClock(int clock) {
    const int quotient = clock / 10;
    // Preserve the signed multiply/shift intermediate as well as its quotient
    // for the raw call boundary; the published time is quotient * 10.
    const unsigned word = static_cast<unsigned>(quotient);
    const unsigned shifted = word - static_cast<unsigned>(clock < 0);
    return ClockReply(word, shifted);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned long long RegistryClockDevice::PublishClock(int rounded, unsigned quotient,
                                                    unsigned shifted) {
    LibraryCell<int>(NFS_AT(bss_009C297C)) = rounded;
    return ClockReply(quotient, shifted);
}

// These calls use private packets below the native saved/outgoing cells.
// Each lifecycle stage returns the held full physical EAX unchanged.
#define DEVICE_STAGE(target) \
    "subl $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t" \
    "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
    "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t" \
    "call %P[" #target "]\n\taddl $8,%%esp\n\t" \
    ".cfi_adjust_cfa_offset -8\n\taddl $32,%%esp\n\t" \
    ".cfi_adjust_cfa_offset -32\n\t"

__attribute__((naked, noipa))
RegistryClockDevice* NFS_THISCALL RegistryClockDevice::Construct(RegistryClockDevice*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tpushl %[callback]\n\t.cfi_adjust_cfa_offset 4\n\t"
        DEVICE_STAGE(active)
        "call %P[record]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %%esi,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\tret"
        : : [callback] "i"(&Tick), [active] "i"(&PublishActive),
            [record] "i"(&Record_862e25));
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL RegistryClockDevice::Destruct(RegistryClockDevice*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tpushl %[callback]\n\t.cfi_adjust_cfa_offset 4\n\t"
        DEVICE_STAGE(active)
        "call %P[forget]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        DEVICE_STAGE(retire)
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        : : [callback] "i"(&Tick), [active] "i"(&PublishActive),
            [forget] "i"(&Forget_862e47), [retire] "i"(&FinishRetirement));
}

__attribute__((naked, noipa))
RegistryClockDevice* NFS_THISCALL RegistryClockDevice::Delete(RegistryClockDevice*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\tmovl %%ecx,%%esi\n\t"
        "pushl %[callback]\n\t.cfi_adjust_cfa_offset 4\n\t"
        DEVICE_STAGE(active)
        "call %P[forget]\n\tmovb 8(%%ebp),%%al\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\ttestb $1,%%al\n\t"
        DEVICE_STAGE(retire)
        "testb $1,%%al\n\tjz 1f\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: movl %%esi,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\tpopl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\tret $4"
        : : [callback] "i"(&Tick), [active] "i"(&PublishActive),
            [forget] "i"(&Forget_862e47), [retire] "i"(&FinishRetirement),
            [release] "i"(&AudioGroupRegistry::Free));
}

__attribute__((naked, noipa)) unsigned RegistryClockDevice::Install() {
    asm volatile(
        "movl %[published],%%ecx\n\ttestl %%ecx,%%ecx\n\tjz 1f\n\t"
        "movl (%%ecx),%%eax\n\tpushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *(%%eax)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl $4\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[allocate]\n\t"
        "movl %%eax,%%esi\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "testl %%esi,%%esi\n\tjz 2f\n\t"
        "pushl %[callback]\n\t.cfi_adjust_cfa_offset 4\n\t"
        DEVICE_STAGE(active)
        "call %P[record]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "2: " DEVICE_STAGE(publish)
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        : : [published] "m"(*reinterpret_cast<RegistryClockDevice* volatile*>(NFS_AT(bss_009C29AC))),
            [allocate] "i"(&AudioGroupRegistry::Allocate), [callback] "i"(&Tick),
            [active] "i"(&PublishActive), [record] "i"(&Record_862e25),
            [publish] "i"(&PublishInstalled));
}

__attribute__((naked, noipa)) int RegistryClockDevice::Tick() {
    asm volatile(
        "movl %[loader],%%ecx\n\txorl %%edx,%%edx\n\t"
        "testl %%ecx,%%ecx\n\tjz 1f\n\t"
        "movl (%%ecx),%%eax\n\tcall *0x10(%%eax)\n\tmovl %%eax,%%edx\n\t"
        "1: subl $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[quantize]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "addl $32,%%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "leal (%%eax,%%eax,4),%%ecx\n\tshll $1,%%ecx\n\t"
        "pushl $0x42\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[publish]\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $32,%%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "call %P[tick]\n\tpopl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [loader] "m"(*reinterpret_cast<void* volatile*>(NFS_AT(bss_009C29A8))),
            [quantize] "i"(&QuantizeClock), [publish] "i"(&PublishClock),
            [tick] "i"(&AudioGroupRegistry::Tick));
}
#undef DEVICE_STAGE
} // namespace nfs::audio

NFS_BIND_CODE(0x0082a220, nfs::audio::RegistryClockDevice::Construct);
NFS_DIAGNOSTIC_CODE(0x0082a220, nfs::audio::RegistryClockDevice::Construct);
NFS_BIND_CODE(0x0082a240, nfs::audio::RegistryClockDevice::Destruct);
NFS_DIAGNOSTIC_CODE(0x0082a240, nfs::audio::RegistryClockDevice::Destruct);
NFS_BIND_CODE(0x0082b5f0, nfs::audio::RegistryClockDevice::Install);
NFS_DIAGNOSTIC_CODE(0x0082b5f0, nfs::audio::RegistryClockDevice::Install);
NFS_BIND_CODE(0x0082b880, nfs::audio::RegistryClockDevice::Delete);
NFS_DIAGNOSTIC_CODE(0x0082b880, nfs::audio::RegistryClockDevice::Delete);
NFS_BIND_CODE(0x0082e7e0, nfs::audio::RegistryClockDevice::Tick);
NFS_DIAGNOSTIC_CODE(0x0082e7e0, nfs::audio::RegistryClockDevice::Tick);
