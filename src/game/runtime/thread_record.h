#pragma once

#include "game/runtime/locale/state.h"
#include <cstddef>

#define NFS_CURRENT_THREAD_RECORD_SYMBOL "nfs_current_thread_record"

namespace nfs::runtime {

struct ExceptionChainNode;
struct SignalAction;
struct TimeFields;

// Storage owned by a C++ thread; unknown fields retain their native names.
// The platform allocates exactly 0x8c bytes and keeps this record published
// until its owned buffers and locale references have all been released.
struct __attribute__((may_alias)) ThreadRecord {
    unsigned threadId;
    int unk_04;
    int errorNumber;
    unsigned systemError;
    unsigned unk_10;
    unsigned randomSeed;
    unsigned unk_18[3];
    char* errorText;
    unsigned unk_28;
    void* unk_2c;
    unsigned unk_30;
    void* unk_34;
    unsigned unk_38;
    void* unk_3c;
    unsigned unk_40;
    TimeFields* calendar;
    void* unk_48;
    unsigned unk_4c;
    unsigned unk_50;
    SignalAction* signalActions;
    unsigned signalException;
    int floatingPointSignalCode;
    ThreadLocaleSnapshot localeSnapshot;
    unsigned unk_68;
    void (*terminateHandler)();
    unsigned unk_70;
    void* exceptionTranslator;
    unsigned unk_78;
    void* currentCppException;
    void* currentCppExceptionContext;
    unsigned pendingExceptionCount;
    ExceptionChainNode* activeExceptionChain;

    static ThreadRecord* Current() __asm__(NFS_CURRENT_THREAD_RECORD_SYMBOL);
    static ThreadRecord* Create();
    static void Release(ThreadRecord* record);
    void InitializeDefaults();
    void ReleaseBuffers();
    // Callbacks below run while the corresponding runtime lock is held.
    void ReleaseCodePageUnlocked();
    void ReleaseLocaleUnlocked();
};
static_assert(sizeof(ThreadRecord) == 0x8c);
static_assert(offsetof(ThreadRecord, errorNumber) == 8);
static_assert(offsetof(ThreadRecord, randomSeed) == 0x14);
static_assert(offsetof(ThreadRecord, systemError) == 0xc);
static_assert(offsetof(ThreadRecord, errorText) == 0x24);
static_assert(offsetof(ThreadRecord, unk_2c) == 0x2c);
static_assert(offsetof(ThreadRecord, unk_34) == 0x34);
static_assert(offsetof(ThreadRecord, unk_3c) == 0x3c);
static_assert(offsetof(ThreadRecord, calendar) == 0x44);
static_assert(offsetof(ThreadRecord, unk_48) == 0x48);
static_assert(offsetof(ThreadRecord, signalActions) == 0x54);
static_assert(offsetof(ThreadRecord, signalException) == 0x58);
static_assert(offsetof(ThreadRecord, floatingPointSignalCode) == 0x5c);
static_assert(offsetof(ThreadRecord, localeSnapshot) == 0x60);
static_assert(offsetof(ThreadRecord, terminateHandler) == 0x6c);
static_assert(offsetof(ThreadRecord, exceptionTranslator) == 0x74);
static_assert(offsetof(ThreadRecord, currentCppException) == 0x7c);
static_assert(offsetof(ThreadRecord, currentCppExceptionContext) == 0x80);
static_assert(offsetof(ThreadRecord, pendingExceptionCount) == 0x84);
static_assert(offsetof(ThreadRecord, activeExceptionChain) == 0x88);

}  // namespace nfs::runtime
