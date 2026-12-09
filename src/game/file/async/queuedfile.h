#pragma once

#include <cstddef>

namespace nfs::file {
struct QueuedReadTiming;
class QueuedFileReadServices;
struct QueuedFile;
struct QueuedFileLink {
    QueuedFile* next;
    QueuedFile* previous;
};
struct QueuedFileOptions {
    int priority;
    int maxReadBytes;
    unsigned deferredCompletion;
    unsigned unk_0c;
};
static_assert(sizeof(QueuedFileOptions) == 0x10);

// The i686 queued-file/bundle pool allocates 0x48-byte records. Native numeric
// consumers borrow pointer-width runtime records from their owning service.
struct QueuedFile {
    QueuedFileLink link;
    void* destination;
    const char* name;
    int offset;
    int length;
    int bytesRead;
    int priority;
    int maxReadBytes;
    union {
        unsigned deferredCompletion;
        unsigned char deferredCompletionByte;
    };
    unsigned unk_28;
    unsigned done;
    void* context;
    unsigned extra;
    unsigned hasExtra;
    int serial;
    int state;
    float startTime;

    static QueuedFile* Construct(void* storage, void* destination, const char* name,
        int offset, int length, unsigned done, void* context,
        const QueuedFileOptions* options);
#if defined(__i386__)
    void BeginRead();
#endif
    void BeginRead(QueuedReadTiming&, QueuedFileReadServices&);
    void CallDoneCallback(int cancelled);
    void Destroy();
    void SetExtra(unsigned value);
    static void ReadDone(void* record);
    static int ComparePriority(void* first, void* second);
    static int OffsetPrecedes(void* first, void* second);
};
#if defined(__i386__)
static_assert(sizeof(QueuedFileLink) == 8);
static_assert(sizeof(QueuedFile) == 0x48);
static_assert(offsetof(QueuedFile, destination) == 0x08);
static_assert(offsetof(QueuedFile, name) == 0x0c);
static_assert(offsetof(QueuedFile, offset) == 0x10);
static_assert(offsetof(QueuedFile, length) == 0x14);
static_assert(offsetof(QueuedFile, bytesRead) == 0x18);
static_assert(offsetof(QueuedFile, priority) == 0x1c);
static_assert(offsetof(QueuedFile, maxReadBytes) == 0x20);
static_assert(offsetof(QueuedFile, deferredCompletionByte) == 0x24);
static_assert(offsetof(QueuedFile, unk_28) == 0x28);
static_assert(offsetof(QueuedFile, done) == 0x2c);
static_assert(offsetof(QueuedFile, context) == 0x30);
static_assert(offsetof(QueuedFile, extra) == 0x34);
static_assert(offsetof(QueuedFile, hasExtra) == 0x38);
static_assert(offsetof(QueuedFile, serial) == 0x3c);
static_assert(offsetof(QueuedFile, state) == 0x40);
static_assert(offsetof(QueuedFile, startTime) == 0x44);
#endif
}  // namespace nfs::file
