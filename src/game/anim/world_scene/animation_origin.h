#pragma once

namespace nfs::anim {
struct AnimationOriginEntries;

// File-independent position words retain their exact floating-point payloads.
struct __attribute__((may_alias)) AnimationOriginPosition {
    union { float x; unsigned xWord; };
    union { float y; unsigned yWord; };
    union { float z; unsigned zWord; };
};
static_assert(sizeof(AnimationOriginPosition) == 12);

class AnimationOrigin {
public:
    static void SetPosition(const AnimationOriginPosition& position, unsigned short heading);
    static bool GetPosition(AnimationOriginPosition& position, unsigned short& heading, bool active);

    // Full physical EAX: the native entry replaces only AL with true.
    static unsigned GetInitialMatrices(float* spin, float* shift, unsigned active);
    static unsigned GetInitialMatricesEntry(float* spin, float* shift, unsigned active);

private:
    static unsigned InitialMatricesIncoming(const volatile unsigned* words, void* scratch);
    // Register results belong to the original external entry, not the game API.
    struct EntryResult { unsigned eax, ecx, edx; };
    static void SetPositionArguments(const volatile unsigned* words, EntryResult& result);
    static void GetPositionArguments(const volatile unsigned* words, EntryResult& result);
    friend struct AnimationOriginEntries;
};
}  // namespace nfs::anim
