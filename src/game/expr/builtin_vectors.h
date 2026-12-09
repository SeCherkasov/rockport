#pragma once

#include <cstddef>

namespace nfs::expr {

// The first word is untouched by the native vector constructor and push_back.
struct BuiltinVector {
    unsigned unknown00;
    void* begin;
    void* end;
    void* capacity;
};
static_assert(sizeof(BuiltinVector) == 0x10);
static_assert(offsetof(BuiltinVector, begin) == 4);
static_assert(offsetof(BuiltinVector, end) == 8);

class BuiltinVectors {
public:
    static constexpr unsigned Count = 5;

    static BuiltinVector* Data() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return vectors_;
#else
        return reinterpret_cast<BuiltinVector*>(0x0091dde8u);
#endif
    }

    static BuiltinVector& ForArity(unsigned arity) { return Data()[arity]; }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static BuiltinVector vectors_[Count];
#endif
};

}  // namespace nfs::expr
