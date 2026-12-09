#pragma once

namespace nfs::audio {

// Indexed message descriptors and the cached bank metadata they belong to.
class MessageBankRecords final {
public:
    static void* Find(void* probe);
    static int ReadRoute(void* probe, void* destination);
    static int ReadKind(void* probe, unsigned* destination);
    static int ReadTableEnd(void* probe, void** destination);
    static unsigned ReadCount(void* probe);

private:
    typedef unsigned Word __attribute__((may_alias));
    struct LookupFrame;
    static void* FindIncoming(volatile Word* input, LookupFrame* frame);
    static int RouteIncoming(volatile Word* input, LookupFrame* frame);
    static int KindIncoming(volatile Word* input, LookupFrame* frame);
    static int TableEndIncoming(volatile Word* input, LookupFrame* frame);
    static unsigned CountIncoming(volatile Word* input, LookupFrame* frame);
};

} // namespace nfs::audio
