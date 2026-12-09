#pragma once

namespace nfs::file {
struct QueuedFile;

// Speculative decoding owns only private bytes. Original callbacks allocate,
// validate and publish resources at their original sequential boundaries.
// Lifecycle/publication belongs to the first preparing thread. Foreign cancel
// only invalidates retained private work; it cannot release an active buffer.
// Jobs share the frame compute budget rather than creating decoder workers.
class ArchiveDecodeCohort final {
public:
    static void Prepare(QueuedFile* first, const QueuedFile* sentinel);
    static bool Consume(const void* owner, const void* source, unsigned sourceBytes,
                        void* destination, unsigned destinationBytes, unsigned& decoded);
    static void BeforeCallback(const QueuedFile* request, int cancelled);
    static void CancelOwner(const void* owner);
    static void CancelRequest(const QueuedFile* request);
};
}  // namespace nfs::file
