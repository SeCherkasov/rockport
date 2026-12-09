#pragma once

namespace nfs::audio {
namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern volatile unsigned char speechBankPublicationFlag;
#else
inline constexpr unsigned kOriginalSpeechBankPublicationFlag = 0x00992294u;
#endif
} // namespace detail

// Completion of one asynchronous speech-bank read advances one queued event.
class SpeechEventRing final {
public:
    static unsigned Advance(void* ring);

    static volatile unsigned char& BankPublicationFlag() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return detail::speechBankPublicationFlag;
#else
        return *reinterpret_cast<volatile unsigned char*>(
            detail::kOriginalSpeechBankPublicationFlag);
#endif
    }

private:
    static unsigned long long Dispatch(unsigned ring, volatile unsigned* frame,
                                       unsigned savedEbx);
    static unsigned Finish(unsigned ring);
};
} // namespace nfs::audio
