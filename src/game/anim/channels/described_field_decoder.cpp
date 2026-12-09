#include "game/anim/channels/described_field_decoder.h"

#include "core/hook.h"

namespace nfs::anim {

// One invocation owns only its cursor and the previous decoded value.
// Descriptors, packed input and output remain borrowed for the operation.
class DescribedFieldDecoder::Unpacking {
public:
    Unpacking(const unsigned short* descriptors, int count,
              const unsigned char* source, void* destination)
        : descriptor_(descriptors), remaining_(count), source_(source),
          destination_(static_cast<unsigned char*>(destination)) {}

    void Run() {
        while (remaining_ != 0) {
            const unsigned short word = *descriptor_;
            ReadValue((word >> 13) & 7);
            FinishPackedByte();
            StoreValue(word);
            ++descriptor_;
            --remaining_;
        }
    }

private:
    void ReadValue(unsigned width) {
        switch (width) {
            case 0:
                value_ = *source_;
                taken_ += 1;
                value_ = (value_ >> (8 - taken_)) & 0x1u;
                break;
            case 1:
                value_ = *source_;
                taken_ += 2;
                value_ = (value_ >> (8 - taken_)) & 0x3u;
                break;
            case 2:
                value_ = *source_;
                taken_ += 4;
                value_ = (value_ >> (8 - taken_)) & 0xfu;
                break;
            case 3:
                value_ = *source_;
                source_ += 1;
                break;
            case 4:
                value_ = *reinterpret_cast<const unsigned short*>(source_);
                source_ += 2;
                break;
            case 5:
                value_ = *reinterpret_cast<const unsigned*>(source_);
                source_ += 4;
                break;
            // Codes six and seven retain the previous descriptor's value.
            default: break;
        }
    }

    void FinishPackedByte() {
        if (taken_ >= 8) {
            source_ += 1;
            taken_ = 0;
        }
    }

    void StoreValue(unsigned short word) {
        const unsigned char places =
            static_cast<unsigned char>(((word >> 11) & 3) + 1);
        const unsigned offset = word & 0xffu;
        if (places == 1) {
            destination_[offset] = static_cast<unsigned char>(value_);
        } else if (places == 2) {
            *reinterpret_cast<unsigned short*>(destination_ + offset) =
                static_cast<unsigned short>(value_);
        } else if (places == 4) {
            *reinterpret_cast<unsigned*>(destination_ + offset) = value_;
        }
        // Three-byte destinations deliberately receive no store.
    }

    const unsigned short* descriptor_;
    int remaining_;
    const unsigned char* source_;
    unsigned char* destination_;
    unsigned value_ = 0;
    unsigned char taken_ = 0;
};

void DescribedFieldDecoder::UnpackFields(const unsigned short* descriptors, int count,
    const unsigned char* source, void* destination) {
    if (count != 0) Unpacking(descriptors, count, source, destination).Run();
}

#if defined(__i386__)
void NFS_THISCALL DescribedFieldDecoder::Unpack(
    void* channel, const unsigned char* source, void* destination) {
    const void* const table = *reinterpret_cast<const void* const*>(
        static_cast<const char*>(channel) + 0x0c);
    const int count = *(static_cast<const unsigned char*>(table) + 0x08);
    if (count == 0) { return; }

    const auto* const descriptors = reinterpret_cast<const unsigned short*>(
        static_cast<const char*>(table) + 0x0a);
    Unpacking(descriptors, count, source, destination).Run();
}
#endif

}  // namespace nfs::anim

#if defined(__i386__)
NFS_BIND_CODE(0x0049def0, nfs::anim::DescribedFieldDecoder::Unpack);
NFS_DIAGNOSTIC_CODE(0x0049def0, nfs::anim::DescribedFieldDecoder::Unpack);
#endif
