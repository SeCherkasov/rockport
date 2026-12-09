#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {
struct SoundStreamChannel;

// Borrowed SpeechModule prefix, identified by constructor 0x0070CED0 and
// vtable 0x008B2228. This is not an allocation-size declaration.
struct SpeechModule {
    unsigned field_0;
    unsigned char pad_4[0x28];
    SoundStreamChannel* stream;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned char pad_44[0x4];
    void* field_48;
    void* field_4c;
    unsigned char field_50;
    unsigned char pad_51[0xb];
    int field_5c;
    int field_60;
    int field_64;
    int field_68;
    unsigned char pad_6c[0x4];
    unsigned char field_70;
    unsigned char pad_71[0x3];
    int field_74;
    unsigned char field_78;
    unsigned char pad_79[0x3];
    void* field_7c;
    int field_80;
    int field_84;
    int field_88;
    unsigned short field_8c;

    // Native void slot +8 transports the final HeapFree physical EAX.
    unsigned LoadBanks() __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL BankTableSlot14(SpeechModule*, unsigned)
        __attribute__((noipa));
    static unsigned NFS_THISCALL LoadBanksEntry(SpeechModule*)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned RequestStream(int state, unsigned completion);
    unsigned QueueStream(const unsigned* position);
    unsigned ReleaseStreamRequest();
    void UpdateStreamState();
    // Raw physical EAX reply from the existing audio free boundary, or zero.
    unsigned CancelPendingRequest();
    static unsigned NFS_THISCALL CancelPendingRequestEntry(SpeechModule*)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned StartNisLoad(unsigned token);

    static SpeechModule* NFS_THISCALL Construct(SpeechModule*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL Destroy(SpeechModule*)
        __attribute__((noipa, force_align_arg_pointer));
    static SpeechModule* NFS_THISCALL DeleteEntry(SpeechModule*, unsigned)
        __attribute__((naked, noipa));

    // Borrowed legacy FuncInfo actions enter with the registration parent's EBP.
    static void UnwindBaseEntry() __attribute__((naked, noipa));
    static void UnwindListEntry() __attribute__((naked, noipa));
    static void UnwindPendingEntry() __attribute__((naked, noipa));

    static unsigned NFS_THISCALL StartNisLoadEntry(SpeechModule*, unsigned)
        __attribute__((naked, noipa));

    static void NFS_THISCALL UpdateStreamStateEntry(SpeechModule*)
        __attribute__((noipa, force_align_arg_pointer));

    static unsigned NFS_THISCALL RequestStreamEntry(SpeechModule*, int, unsigned, unsigned)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL QueueStreamEntry(SpeechModule*, const unsigned*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ReleaseStreamEntry(SpeechModule*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));

private:
    static unsigned LoadNisIncoming(SpeechModule*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned RequestIncoming(SpeechModule*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned QueueIncoming(SpeechModule*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(SpeechModule, stream) == 0x2c);
static_assert(offsetof(SpeechModule, field_30) == 0x30);
static_assert(offsetof(SpeechModule, field_34) == 0x34);
static_assert(offsetof(SpeechModule, field_38) == 0x38);
static_assert(offsetof(SpeechModule, field_40) == 0x40);
static_assert(offsetof(SpeechModule, field_48) == 0x48);
static_assert(offsetof(SpeechModule, field_4c) == 0x4c);
static_assert(offsetof(SpeechModule, field_50) == 0x50);
static_assert(offsetof(SpeechModule, field_7c) == 0x7c);
static_assert(offsetof(SpeechModule, field_84) == 0x84);
static_assert(offsetof(SpeechModule, field_88) == 0x88);
static_assert(offsetof(SpeechModule, field_8c) == 0x8c);
static_assert(offsetof(SpeechModule, field_0) == 0x0);
static_assert(offsetof(SpeechModule, field_3c) == 0x3c);
static_assert(offsetof(SpeechModule, field_5c) == 0x5c);
static_assert(offsetof(SpeechModule, field_60) == 0x60);
static_assert(offsetof(SpeechModule, field_64) == 0x64);
static_assert(offsetof(SpeechModule, field_68) == 0x68);
static_assert(offsetof(SpeechModule, field_70) == 0x70);
static_assert(offsetof(SpeechModule, field_74) == 0x74);
static_assert(offsetof(SpeechModule, field_78) == 0x78);
static_assert(offsetof(SpeechModule, field_80) == 0x80);

}  // namespace nfs::audio
