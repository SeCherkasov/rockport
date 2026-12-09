#pragma once

namespace nfs::net {

// Process-wide address rewrite configuration. The second tagged word has no
// established consumer contract and retains its unknown meaning.
class SocketAddressConfiguration final {
public:
    __attribute__((naked, noipa))
    static int Configure(unsigned tag, unsigned unk_04, const void* rules);
    __attribute__((noipa, force_align_arg_pointer)) static void Reset();
    // Matching rules copy the complete sixteen-byte record before rereading
    // the replacement word; the scratch and rule table may overlap.
    __attribute__((noipa, force_align_arg_pointer))
    static const void* Rewrite(const void* address, void* scratch);
    __attribute__((naked, noipa)) static const void* RewriteNative();
private:
    __attribute__((noipa, force_align_arg_pointer)) static unsigned char* Rules();
};

} // namespace nfs::net
