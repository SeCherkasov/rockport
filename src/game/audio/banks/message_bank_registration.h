#pragma once

namespace nfs::audio {
// Claim a bank for an owner, bind its module, or release its cached pair.
class MessageBankRegistration final {
public:
    static int Claim(void* record, unsigned owner);
    static int Release(void* record, unsigned owner);
    static int ClaimDefault(void* record);
private:
    typedef unsigned Word __attribute__((may_alias));
    static int ClaimIncoming(volatile Word* input);
    static int ReleaseIncoming(volatile Word* input);
};
} // namespace nfs::audio
