#pragma once

#include <cstddef>

namespace nfs::frontend {

struct __attribute__((may_alias)) SmsRecord {
    unsigned char kind;
    unsigned char status;
    unsigned short sequence;

    unsigned char ShouldDisplay() const;
};

// The proved prefix of the profile's SMS storage; the surrounding save format
// remains owned by the profile. No additional bytes are initialized here.
struct __attribute__((may_alias)) SmsInbox {
    unsigned char unk_00[0x12];
    SmsRecord records[150];
    unsigned short lastSequence;

    static SmsInbox& Current();
    static void DeliverDirect(int id);
    static void Show(int id);
    SmsRecord* Find(unsigned id);
    unsigned short NextSequence();
};

static_assert(sizeof(SmsRecord) == 4);
static_assert(offsetof(SmsRecord, status) == 1);
static_assert(offsetof(SmsRecord, sequence) == 2);
static_assert(offsetof(SmsInbox, records) == 0x12);
static_assert(offsetof(SmsInbox, lastSequence) == 0x26a);

}  // namespace nfs::frontend
