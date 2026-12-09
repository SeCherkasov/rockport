#pragma once
#include <cstddef>

namespace nfs::net {
union __attribute__((may_alias)) VoiceMixName {
    volatile unsigned words[5];
    volatile unsigned char bytes[20];
};
struct __attribute__((may_alias)) VoiceMixSlot {
    VoiceMixName name;
    volatile unsigned packetFlag;
    volatile int decoderPosition;
};
struct __attribute__((may_alias)) VoiceMixTableState {
    void* volatile channels;
    volatile int slotCount;
};
static_assert(sizeof(VoiceMixName) == 0x14);
static_assert(offsetof(VoiceMixSlot, packetFlag) == 0x14);
static_assert(offsetof(VoiceMixSlot, decoderPosition) == 0x18);
static_assert(sizeof(VoiceMixSlot) == 0x1c);
static_assert(offsetof(VoiceMixTableState, slotCount) == 4);
static_assert(sizeof(VoiceMixTableState) == 8);

struct __attribute__((packed, may_alias)) VoiceMixPacketHeader {
    volatile unsigned byteCount;
    volatile unsigned unk_04;
    volatile unsigned char flag;
};
static_assert(offsetof(VoiceMixPacketHeader, flag) == 8);
static_assert(sizeof(VoiceMixPacketHeader) == 9);

class VoiceMixTable final {
public:
    static VoiceMixTableState* Create(int slots, void* channels);
    static void Route(VoiceMixTableState* table, const char* name, const void* packet);
    static void* Edit(VoiceMixTableState* table, const char* name, int add);
private:
    typedef unsigned ArgumentWord __attribute__((may_alias));
    static VoiceMixTableState* CreateIncoming(const volatile ArgumentWord* input);
    static void RouteIncoming(const volatile ArgumentWord* input);
    static unsigned long long EditIncoming(volatile ArgumentWord* input);
};
} // namespace nfs::net
