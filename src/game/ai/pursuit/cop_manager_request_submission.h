#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {
struct AICopManager;
namespace cop {
struct __attribute__((may_alias)) SpawnSubmissionArguments {
    const void* volatile at;
    const void* volatile toward;
    const char* volatile name;
    volatile unsigned char pursue;
    unsigned char unk_d[3];
    volatile unsigned char roadblock;
    unsigned char unk_11[3];
};
static_assert(sizeof(SpawnSubmissionArguments) == 0x14);
static_assert(offsetof(SpawnSubmissionArguments, roadblock) == 0x10);
struct SpawnSubmissionValue {
    unsigned at[3];
    unsigned toward[3];
    char name[32];
    unsigned char pursue;
    unsigned char roadblock;
    unsigned char unk_3a[2];
};
static_assert(sizeof(SpawnSubmissionValue) == 0x3c);
struct __attribute__((may_alias)) BreakerMessage {
    unsigned unk_0[4];
    volatile unsigned centre[3];
    volatile unsigned delayWord;
    volatile unsigned radiusWord;
};
static_assert(offsetof(BreakerMessage, centre) == 0x10);
static_assert(offsetof(BreakerMessage, radiusWord) == 0x20);
struct BreakerSubmissionValue {
    unsigned centre[3];
    float deadline;
    unsigned radius;
};
static_assert(sizeof(BreakerSubmissionValue) == 0x14);
struct __attribute__((may_alias)) SubmissionLinks {
    SubmissionLinks* volatile next;
    SubmissionLinks* volatile previous;
};
struct __attribute__((may_alias)) SubmissionQueue {
    unsigned allocator;
    SubmissionLinks* volatile head;
    volatile unsigned count;
};
static_assert(sizeof(SubmissionQueue) == 0xc);
struct PendingSubmission {
    SubmissionQueue* queue;
    SubmissionLinks* head;
    SubmissionLinks* node;
    unsigned Publish();
};
class SpawnSubmission {
public:
    SpawnSubmission(AICopManager& owner, SpawnSubmissionArguments& arguments)
        : owner(owner), arguments(arguments) {}
    unsigned Run();
private:
    void CaptureVectorsAndFlags();
    void CopyNameAndCreateNode();
    AICopManager& owner;
    SpawnSubmissionArguments& arguments;
    struct Scratch {
        SpawnSubmissionValue value;
        const char* name;
        unsigned secondFlag;
    } scratch;
    PendingSubmission pending;
};
class BreakerSubmission {
public:
    BreakerSubmission(AICopManager& owner, const BreakerMessage& message)
        : owner(owner), message(message) {}
    unsigned Run();
private:
    void CaptureMessage();
    void SetDeadlineAndCreateNode();
    AICopManager& owner;
    const BreakerMessage& message;
    struct Scratch {
        BreakerSubmissionValue value;
        unsigned delayWord;
        unsigned radiusWord;
    } scratch;
    PendingSubmission pending;
};
}  // namespace cop
void NFS_THISCALL SpawnCop_439dd0(void*, const void*, const void*, const char*, int, int);
void NFS_THISCALL StopCops_439e60(void*, void*);
}  // namespace nfs::ai
