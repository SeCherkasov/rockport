#pragma once

#include "game/audio/streams/stream_buffer_budget.h"

namespace nfs::audio {
// Borrowed STRM prefixes; these declarations do not allocate the full stream.
struct __attribute__((may_alias)) StreamRequestRecord {
    volatile unsigned key;
    volatile unsigned state;
    volatile unsigned previous;
    volatile unsigned next;
    unsigned char unk_10[0x114];
    volatile unsigned ringEnd;
};
static_assert(sizeof(StreamRequestRecord) == 0x128);
static_assert(offsetof(StreamRequestRecord, ringEnd) == 0x124);

struct __attribute__((may_alias)) StreamReader {
    volatile unsigned header;
    volatile unsigned group;
    volatile unsigned remainingBytes;
    volatile unsigned cursor;
};
static_assert(sizeof(StreamReader) == 0x10);

struct __attribute__((may_alias)) StreamRequestHeader {
    volatile unsigned tag;
    thread::SystemMutex mutex;
    volatile unsigned requests;
    volatile unsigned requestCount;
    unsigned char unk_28[8];
    volatile unsigned readers;
    volatile unsigned readerCount;
    volatile unsigned ringBase;
    volatile unsigned wrapOrigin;
    volatile unsigned ringEnd;
    volatile unsigned state;
    volatile unsigned fallbackPosition;
    volatile unsigned priority;
    volatile unsigned lowWaterMark;
    volatile unsigned priorityPending;
    volatile unsigned bytesUsed;
    volatile unsigned readCursor;
    volatile unsigned writeCursor;
    unsigned unk_64;
    volatile unsigned headRequest;
};
static_assert(offsetof(StreamRequestHeader, mutex) == 4);
static_assert(offsetof(StreamRequestHeader, requests) == 0x20);
static_assert(offsetof(StreamRequestHeader, requestCount) == 0x24);
static_assert(offsetof(StreamRequestHeader, readers) == 0x30);
static_assert(offsetof(StreamRequestHeader, readerCount) == 0x34);
static_assert(offsetof(StreamRequestHeader, wrapOrigin) == 0x3c);
static_assert(offsetof(StreamRequestHeader, state) == 0x44);
static_assert(offsetof(StreamRequestHeader, bytesUsed) ==
              offsetof(StreamBufferBudgetState, bytesUsed));
static_assert(offsetof(StreamRequestHeader, readCursor) == 0x5c);
static_assert(offsetof(StreamRequestHeader, writeCursor) == 0x60);
static_assert(offsetof(StreamRequestHeader, headRequest) == 0x68);

struct StreamRequestLifecycle {
    static unsigned ReleaseBlock(void* reader, unsigned* block);
    static unsigned CancelRequest(void* reader, unsigned key);
    // Native entries retain the actual two words, including Cancel's S4 store.
    static unsigned ReleaseEntry(void*, unsigned*) __attribute__((naked, noipa));
    static unsigned CancelEntry(void*, unsigned) __attribute__((naked, noipa));
private:
    static unsigned ReleaseIncoming(volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CancelIncoming(volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
