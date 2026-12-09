#include "game/audio/capture/sound_capture_session.h"
#include "core/original.h"
#include "platform/audio.h"

#include <bit>

namespace nfs::audio {
void* CopyBlock_819670(void* destination, const void* source, unsigned bytes);

namespace {
volatile SoundCaptureState& State() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<volatile SoundCaptureState*>(0x009C22C8u);
#else
    return soundCaptureState;
#endif
}

struct CaptureFormat {
    unsigned short tag;
    unsigned short channels;
    int rate;
    unsigned averageBytes;
    unsigned short blockBytes;
    unsigned short sampleBits;
    unsigned short extraBytes;
};
static_assert(offsetof(CaptureFormat, extraBytes) == 0x10);

struct CaptureDescription {
    unsigned size;
    unsigned flags;
    unsigned bytes;
    unsigned reserved;
    CaptureFormat* format;
    unsigned unk_14;
    unsigned unk_18;
};
static_assert(sizeof(CaptureDescription) == 0x1c);
} // namespace

int SoundCaptureSession::OpenIncoming(const volatile unsigned* input) {
    auto& state = State();
    if (state.device != nullptr) return -18;

    const unsigned rateWord = input[2];
    const int intervalFrames = std::bit_cast<int>(rateWord * 300u) / 1000;
    const unsigned block = input[0];
    state.capturedFrames = 0;
    state.deliveredFrames = 0;
    state.lastReadFrame = 0;
    state.blockFrames = block;
    unsigned blocks = static_cast<unsigned>(intervalFrames) / block + 1u;
    if (std::bit_cast<int>(blocks) < 3) blocks = 3;
    const unsigned ring = blocks * block;

    // Bits is read after the counter publications, as in 0x0082025A.
    const int bits = std::bit_cast<int>(input[1]);
    CaptureFormat format;
    format.sampleBits = static_cast<unsigned short>(bits);
    format.blockBytes = static_cast<unsigned short>(bits >> 3);
    const unsigned blockBytes = format.blockBytes;
    format.averageBytes = blockBytes * rateWord;
    CaptureDescription description;
    description.bytes = blockBytes * ring;
    state.ringFrames = ring;
    format.channels = 1;
    format.tag = 1;
    format.rate = std::bit_cast<int>(rateWord);
    format.extraBytes = 0;
    state.frameShift = blockBytes >> 1;
    description.size = 0x1c;
    description.flags = 0;
    description.reserved = 0;
    description.format = &format;
    // The two trailing description words remain unwritten.
    auto* deviceOut = const_cast<void**>(&state.device);
    if (platform::audio::OpenCaptureDevice(nullptr, deviceOut, nullptr) != 0)
        return -1;
    void* const device = state.device;
    auto* bufferOut = const_cast<void**>(&state.buffer);
    if (platform::audio::CreateCaptureBuffer(device, &description, bufferOut,
                                            nullptr) == 0) {
        void* const buffer = state.buffer;
        if (platform::audio::StartCaptureBuffer(buffer, 1) == 0) return 0;
    }
    Close();
    return -1;
}

int SoundCaptureSession::ReadIncoming(const volatile unsigned* input) {
    auto& state = State();
    unsigned captureByte;
    unsigned readByte;
    void* const positionBuffer = state.buffer;
    if (platform::audio::CaptureBufferPosition(positionBuffer, &captureByte,
                                               &readByte) != 0) return -1;
    const unsigned shift = state.frameShift & 31u;
    const unsigned previous = state.lastReadFrame;
    const unsigned read = readByte >> shift;
    const unsigned step = read >= previous ? read - previous
        : state.ringFrames - previous + read;
    state.capturedFrames = state.capturedFrames + step;
    const unsigned delivered = state.deliveredFrames;
    const unsigned captured = state.capturedFrames;
    state.lastReadFrame = read;
    const unsigned block = state.blockFrames;
    if (captured - delivered < block) return -1;

    const unsigned bytes = block << shift;
    const unsigned offset = (delivered % state.ringFrames) << shift;
    void* first;
    unsigned firstBytes;
    void* const lockBuffer = state.buffer;
    if (platform::audio::LockCaptureBuffer(lockBuffer, offset, bytes, &first,
                &firstBytes, nullptr, nullptr, 0) != 0) return -1;

    const unsigned copyFrames = state.blockFrames;
    const unsigned copyShift = state.frameShift;
    const unsigned copyBytes = copyFrames << (copyShift & 31u);
    void* const destination = reinterpret_cast<void*>(input[0]);
    CopyBlock_819670(destination, first, copyBytes);
    void* const unlockBuffer = state.buffer;
    if (platform::audio::UnlockCaptureBuffer(unlockBuffer, first, firstBytes,
                                             nullptr, 0) != 0) return -1;
    const unsigned completed = state.blockFrames;
    state.deliveredFrames = state.deliveredFrames + completed;
    return 0;
}

int SoundCaptureSession::Close() {
    auto& state = State();
    void* const device = state.device;
    if (device != nullptr) platform::audio::ReleaseDevice(device);
    state.device = nullptr;
    state.buffer = nullptr;
    return 0;
}
} // namespace nfs::audio
