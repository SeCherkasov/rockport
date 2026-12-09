#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
constinit AudioCallbackRegistryStorage audioCallbackRegistryStorage{};

namespace {
constexpr auto kDeviceCallbackTable = &audioCallbackRegistryStorage.deviceCallbacks[0];

using Callback = SoundCallbackRegistry::Callback;
typedef Callback* CallbackSlot __attribute__((may_alias));
volatile signed char& SignedCount() {
    return *reinterpret_cast<volatile signed char*>(NFS_ADDR(AudioCallbackState().library.deviceCallbackCount));
}
volatile unsigned char& CountByte() {
    return *reinterpret_cast<volatile unsigned char*>(NFS_ADDR(AudioCallbackState().library.deviceCallbackCount));
}
volatile CallbackSlot& Entry(int index) {
    // Negative signed counts intentionally reach before the table, as native.
    const unsigned address = NFS_ADDR(AudioCallbackState().deviceCallbacks) +
        static_cast<unsigned>(index) * 4u;
    return *reinterpret_cast<volatile CallbackSlot*>(address);
}
} // namespace

int SoundCallbackRegistry::AppendIncoming(Callback* const volatile* input) {
    const int index = SignedCount();
    Callback* const callback = *input;
    Entry(index) = callback;
    // A negative-index store can overlap the count byte. Increment the byte
    // that exists after that store, rather than the held insertion index.
    asm volatile("incb %0" : "+m"(CountByte()) :: "memory", "cc");
    return index;
}
int SoundCallbackRegistry::RemoveIncoming(Callback* const volatile* input) {
    const int length = SignedCount();
    int index = 0;
    if (length <= 0) return index;
    for (;;) {
        Callback* const callback = Entry(index);
        // Materialize the held table word before borrowing the input cell;
        // do not fold its read into the comparison after the input reload.
        asm volatile("" :: "r"(callback) : "memory");
        // The original argument is borrowed anew after each table read.
        Callback* const wanted = *input;
        if (callback == wanted) break;
        if (++index >= length) return index;
    }
    asm volatile("decb %0" : "+m"(CountByte()) :: "memory", "cc");
    // Compact against the fresh count after every move; do not retain the
    // initial search length or the count observed just after decrement.
    while (index < static_cast<int>(SignedCount())) {
        Callback* const next = Entry(index + 1);
        Entry(index) = next;
        ++index;
    }
    return index;
}

int SoundCallbackRegistry::Append(Callback*) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\tret"
                 :: "i"(&AppendIncoming) : "memory", "cc");
}
int SoundCallbackRegistry::Remove(Callback*) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\tret"
                 :: "i"(&RemoveIncoming) : "memory", "cc");
}
unsigned SoundCallbackRegistry::Dispatch() {
    asm volatile(
        // Keep the conditional native ESI home and each no-word callback
        // return cell in place, including the incoming-EAX no-work paths.
        "cmpb $0,%[enabled]\n\tje 2f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\txor %%esi,%%esi\n\t"
        "cmpb $0,%[count]\n\tjle 1f\n\t"
        "0: call *%c[table](,%%esi,4)\n\tmovsbl %[count],%%eax\n\tinc %%esi\n\t"
        "cmp %%eax,%%esi\n\tjl 0b\n\t"
        "1: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t2: ret"
        :: [enabled] "m"(*reinterpret_cast<volatile unsigned char*>(NFS_ADDR(AudioCallbackState().library.ready))),
           [count] "m"(*reinterpret_cast<volatile signed char*>(NFS_ADDR(AudioCallbackState().library.deviceCallbackCount))),
           [table] "i"(kDeviceCallbackTable) : "memory", "cc");
}
void SoundCallbackRegistry::Pump(unsigned, int) {
    asm volatile("jmp %P0" :: "i"(&Dispatch));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0081ba5d, nfs::audio::SoundCallbackRegistry::Append);
NFS_DIAGNOSTIC_CODE(0x0081ba5d, nfs::audio::SoundCallbackRegistry::Append);
NFS_BIND_CODE(0x0081ba76, nfs::audio::SoundCallbackRegistry::Remove);
NFS_DIAGNOSTIC_CODE(0x0081ba76, nfs::audio::SoundCallbackRegistry::Remove);
NFS_BIND_CODE(0x0081bab9, nfs::audio::SoundCallbackRegistry::Dispatch);
NFS_DIAGNOSTIC_CODE(0x0081bab9, nfs::audio::SoundCallbackRegistry::Dispatch);
NFS_BIND_CODE(0x0081d738, nfs::audio::SoundCallbackRegistry::Pump);
NFS_DIAGNOSTIC_CODE(0x0081d738, nfs::audio::SoundCallbackRegistry::Pump);
