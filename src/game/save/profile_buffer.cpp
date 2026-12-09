#include "game/save/profile_buffer.h"
#include "game/hash/md5.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::save {
namespace {
template<class T> volatile T& Cell(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
void Initialize(hash::Md5* digestor) {
    volatile hash::Md5& context = *digestor;
    context.unknown_00 = NFS_AT(rdata_008A071C);
    context.length = 0;
    context.state[0] = 0x67452301u;
    context.state[1] = 0xefcdab89u;
    context.state[2] = 0x98badcfeu;
    context.state[3] = 0x10325476u;
    context.finished = 0;
}
// Own the digest's C++ lifetime.
// The dispatch reset is an unwind action only; a successful operation disarms it.
class SignatureOperation {
public:
    SignatureOperation(const void* data, unsigned size, const void* expected)
        : data_(data), size_(size), expected_(expected) {}

    SignatureOperation(const void* data, unsigned size, void* output, const void* end)
        : data_(data), size_(size), output_(output), end_(end), writing_(true) {}

    unsigned Run() {
        platform::RunWithRuntimeCleanup(Execute, Cleanup, this);
        return result_;
    }

private:
    void FeedAndFinish() {
        Initialize(&digestor_);
        armed_ = true;
        hash::Md5Update(&digestor_, static_cast<const char*>(data_),
                        static_cast<int>(size_));
        hash::Md5Digest(&digestor_);
    }

    void WriteDigest() {
        const unsigned digest = Address(hash::Md5Digest(&digestor_));
        const unsigned output = Address(output_);
        const unsigned end = Address(end_);
        result_ = digest;
        if (output + 16u <= end) {
            // Keep the native interleaved loads/stores, including overlapping
            // output ranges. The last source word is also the full Sign reply.
            Cell<unsigned>(output) = Cell<unsigned>(digest);
            Cell<unsigned>(output + 4u) = Cell<unsigned>(digest + 4u);
            Cell<unsigned>(output + 8u) = Cell<unsigned>(digest + 8u);
            result_ = Cell<unsigned>(digest + 12u);
            Cell<unsigned>(output + 12u) = result_;
        }
    }

    void CompareDigest() {
        const unsigned expected = Address(expected_);
        const unsigned digest = Address(hash::Md5Digest(&digestor_));
        bool equal = true;
        for (unsigned offset = 0; offset < 16; offset += 4) {
            const unsigned left = Cell<unsigned>(digest + offset);
            const unsigned right = Cell<unsigned>(expected + offset);
            if (left != right) { equal = false; break; }
        }
        // Check's formal reply is the byte bool; private pointer residue is
        // not part of this interface.
        result_ = static_cast<unsigned>(equal);
    }

    static void Execute(void* payload) {
        auto& operation = *static_cast<SignatureOperation*>(payload);
        operation.FeedAndFinish();
        if (operation.writing_) operation.WriteDigest();
        else operation.CompareDigest();
        operation.armed_ = false;
    }

    static void Cleanup(void* payload) {
        auto& operation = *static_cast<SignatureOperation*>(payload);
        if (operation.armed_) {
            operation.armed_ = false;
            hash::Md5ResetDispatch(&operation.digestor_);
        }
    }

    const void* data_;
    unsigned size_;
    const void* expected_ = nullptr;
    void* output_ = nullptr;
    const void* end_ = nullptr;
    bool writing_ = false;
    volatile bool armed_ = false;
    unsigned result_;
    hash::Md5 digestor_;
};
}  // namespace

// Original 57F920 returns the last digest word on write (or the digest
// address if the destination is too short). Its one caller is the profile writer.
unsigned ProfileSignature::Sign(const void* data, void* output, unsigned size, const void* end) {
    SignatureOperation operation(data, size, output, end);
    return operation.Run();
}

bool ProfileSignature::Matches(const void* data, const void* expected, unsigned size) {
    SignatureOperation operation(data, size, expected);
    return operation.Run() != 0;
}
}  // namespace nfs::save
