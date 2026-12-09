#include "game/audio/mixer/nfsmixmapstate.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kPools = 4;
constexpr unsigned kDirectory = 0x0c;
constexpr unsigned kMarker = 0x38;
constexpr unsigned kReplacementIndex = 0x40;
constexpr unsigned kRecordCount = 0x54;
constexpr unsigned kCodedWords = 8;
constexpr unsigned kExpandedCount = 8;
constexpr unsigned kPoolStorage = 0x1b4;
constexpr unsigned kPoolUsed = 0x1d0;
constexpr unsigned kCarriedBits = 0xffff07ffu;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
unsigned KindOf(unsigned word) { return (word >> 16) & 0xffu; }

class SubChannelIndexRecord {
public:
    SubChannelIndexRecord(unsigned owner, unsigned pair)
        : owner_(owner), pair_(pair), header_(Field(pair)), source_(Field(header_)) {}

    void CountExpandedWords() {
        unsigned left = Field<unsigned char>(source_, 2);
        words_ = source_ + kCodedWords;
        if (left == 0) return;
        const unsigned marker = Field(owner_, kMarker);
        unsigned cursor = words_;
        do {
            const unsigned kind = KindOf(Field(cursor));
            cursor += 4;
            if (kind == marker) {
                ++total_;
            } else {
                const unsigned pools = Field(owner_, kPools);
                total_ += Field(pools, kind * 4u + 4u);
            }
            --left;
        } while (left != 0);
    }

    void ReserveAndPublishRun() {
        const unsigned pools = Field(owner_, kPools);
        const unsigned used = Field(pools, kPoolUsed);
        const unsigned storage = Field(pools, kPoolStorage);
        destination_ = storage + used * 4u;
        Field(pools, kPoolUsed) = used + total_;
        const unsigned sink = Field(pair_, 4);
        Field(sink) = destination_;
        const unsigned header = Field(pair_);
        Field(header, kExpandedCount) = total_;
    }

    void EmitExpandedWords() {
        // Publications can alias either pointer in the directory pair.
        const unsigned header = Field(pair_);
        unsigned cursor = Field(header) + kCodedWords;
        const unsigned sink = Field(pair_, 4);
        unsigned out = Field(sink);
        if (Signed(total_) <= 0) return;
        unsigned written = 0;
        do {
            const unsigned word = Field(cursor);
            cursor += 4;
            const unsigned carried = word & kCarriedBits;
            const unsigned kind = KindOf(word);
            if (kind == Field(owner_, kMarker)) {
                const unsigned index = Field(owner_, kReplacementIndex);
                Field(out) = (index << 11) | carried;
                out += 4;
            } else {
                const unsigned pools = Field(owner_, kPools);
                const unsigned run = Field(pools, kind * 4u + 4u);
                --written;
                if (Signed(run) > 0) {
                    written += run;
                    unsigned ordinal = 0;
                    do {
                        Field(out) = (ordinal << 11) | carried;
                        out += 4;
                        ++ordinal;
                    } while (Signed(ordinal) < Signed(run));
                }
            }
            // Native counts output width: DEC, optional ADD run, then INC.
            ++written;
        } while (Signed(written) < Signed(total_));
    }

private:
    unsigned owner_;
    unsigned pair_;
    unsigned header_;
    unsigned source_;
    unsigned words_ = 0;
    unsigned total_ = 0;
    unsigned destination_ = 0;
};
}  // namespace

void NFS_THISCALL NFSMixMapState::InitializeSubChannels(NFSMixMapState* self) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    if (Signed(Field(owner, kRecordCount)) <= 0) return;
    unsigned index = 0;
    do {
        const unsigned directory = Field(owner, kDirectory);
        SubChannelIndexRecord record(owner, directory + index * 8u);
        record.CountExpandedWords();
        record.ReserveAndPublishRun();
        record.EmitExpandedWords();
        ++index;
    } while (Signed(index) < Signed(Field(owner, kRecordCount)));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3ab0, nfs::audio::NFSMixMapState::InitializeSubChannels);
NFS_DIAGNOSTIC_CODE(0x004e3ab0, nfs::audio::NFSMixMapState::InitializeSubChannels);
