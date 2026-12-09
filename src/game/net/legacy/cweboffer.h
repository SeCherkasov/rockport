#pragma once

#include <cstddef>

namespace nfs::net {

// CWebOffer, as its methods read it. Offsets are from the bodies at
// 0x008428E0; `this` is the object itself in each. The size is not known.
// Document capacity +4 and command fields +210 are also used by 8421C0/842690.
// The fields at +0x0, +0x8, +0x1210, +0x122C, +0x1230, +0x1234, +0x1238 are
// from the bodies at 0x00843290, 0x00844150.
struct CWebOffer {
    char* field_0;
    unsigned documentCapacity;
    char field_8;
    unsigned char pad_9[0xff];
    void* field_108;
    unsigned char pad_10c[0x100];
    unsigned recordType;
    char commandFields[0x1000];
    const char* field_1210;
    char* sectionStart;
    char* sectionEnd;
    char* pendingBegin;
    char* pendingEnd;
    void* field_1224;
    char* heldDocument;
    int field_122c;
    char* field_1230;
    unsigned field_1234;
    unsigned field_1238;

    static char* FindMarker(CWebOffer* offer, char* from, const char* key)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned Navigate(CWebOffer* offer, const char* destination)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned RemoveSection(CWebOffer* offer, const char* name)
        __attribute__((noipa, force_align_arg_pointer));
    // The compatibility entry preserves the incoming word on an empty line.
    static unsigned ApplyCommands(CWebOffer* offer, char* line)
        __attribute__((naked, noipa));
    static unsigned ExpandRequestLine(CWebOffer* offer, const char* first,
                                      const char* second, const char* third)
        __attribute__((naked, noipa));

private:
    static unsigned ExpandBorrowed(const volatile unsigned* arguments)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ApplyWithReply(CWebOffer* offer, char* line, unsigned reply)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(CWebOffer, field_0) == 0x0);
static_assert(offsetof(CWebOffer, documentCapacity) == 0x4);
static_assert(offsetof(CWebOffer, recordType) == 0x20c);
static_assert(offsetof(CWebOffer, commandFields) == 0x210);
static_assert(offsetof(CWebOffer, sectionStart) == 0x1214);
static_assert(offsetof(CWebOffer, pendingEnd) == 0x1220);
static_assert(offsetof(CWebOffer, heldDocument) == 0x1228);
static_assert(offsetof(CWebOffer, field_8) == 0x8);
static_assert(offsetof(CWebOffer, field_108) == 0x108);
static_assert(offsetof(CWebOffer, field_1210) == 0x1210);
static_assert(offsetof(CWebOffer, field_1224) == 0x1224);
static_assert(offsetof(CWebOffer, field_122c) == 0x122c);
static_assert(offsetof(CWebOffer, field_1230) == 0x1230);
static_assert(offsetof(CWebOffer, field_1234) == 0x1234);
static_assert(offsetof(CWebOffer, field_1238) == 0x1238);

}  // namespace nfs::net
