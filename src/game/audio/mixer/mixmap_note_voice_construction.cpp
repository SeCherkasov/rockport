#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"

namespace nfs::audio {
// Existing amplitude lookup; numerical policy and implementation are unchanged.
int Lookup_4e4120(int value);

namespace {
constexpr unsigned kPools = 4;
constexpr unsigned kVoiceDirectory = 8;
constexpr unsigned kFormat = 0x1c;
constexpr unsigned kNoteBlock = 0x20;
constexpr unsigned kLayer = 0x40;
constexpr unsigned kCreatedCount = 0x48;
constexpr unsigned kVoicesUsed = 0xe8;
constexpr unsigned kVoices = 0x13c;
constexpr unsigned kFullLevel = 0x7fff;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }

// Both original local words are exposed to the intern callback. The parameter
// word is read again at the end of the iteration, after every callback.
struct NotePacket {
    volatile unsigned packed;
    volatile unsigned parameters;
};
static_assert(sizeof(NotePacket) == 8);
static_assert(offsetof(NotePacket, parameters) == 4);


class NoteVoiceConstruction {
public:
    explicit NoteVoiceConstruction(unsigned owner) : owner_(owner) {}

    bool PublishDirectory() {
        const unsigned format = Field(owner_, kFormat);
        const unsigned placement = Field(format, 4);
        Field(owner_, kCreatedCount) = 0;
        if (Signed(placement) < 0) return false;
        block_ = format + placement;
        Field(owner_, kNoteBlock) = block_;
        if (Signed(Field(block_)) <= 0) return false;
        const unsigned pools = Field(owner_, kPools);
        const unsigned used = Field(pools, kVoicesUsed);
        const unsigned storage = Field(pools, kVoices);
        Field(owner_, kVoiceDirectory) = storage + used * 8u;
        cursor_ = block_ + 0x10u;
        return Signed(Field(block_)) > 0;
    }

    void BuildVoice() {
        PrepareNote();
        const unsigned voice = ClaimVoice();
        Construct(voice);
        PublishVoiceHeader(voice);
        SetAmplitude(voice);
        PublishNoteLinks(voice);
    }

    bool AdvanceNote() {
        const unsigned count = Field(owner_, kCreatedCount);
        Field(owner_, kCreatedCount) = count + 1u;
        const unsigned parameters = packet_.parameters;
        const unsigned block = Field(owner_, kNoteBlock);
        const unsigned next = cursor_ + ((parameters >> 16) & 0x1fu) * 4u + 8u;
        const unsigned bound = Field(block);
        cursor_ = next;
        ++index_;
        return Signed(index_) < Signed(bound);
    }

private:
    void PrepareNote() {
        const unsigned packed = Field(cursor_);
        const unsigned layer = Field(owner_, kLayer);
        const unsigned parameters = Field(cursor_, 4);
        packet_.packed = (packed & 0xffff07ffu) | (layer << 11);
        packet_.parameters = parameters;
        const unsigned internPools = Field(owner_, kPools);
        interned_ = reinterpret_cast<unsigned>(NFSMixMap::InternInputRecord(
            static_cast<NFSMixMap*>(Pointer(internPools)), &packet_.packed));
        const unsigned freshLayer = Field(owner_, kLayer);
        const unsigned shapePools = Field(owner_, kPools);
        shaped_ = reinterpret_cast<unsigned>(NFSMixMap::EmitNoteInputWords(
            static_cast<NFSMixMap*>(Pointer(shapePools)), Pointer(cursor_), freshLayer));
    }

    unsigned ClaimVoice() {
        const unsigned pools = Field(owner_, kPools);
        const unsigned used = Field(pools, kVoicesUsed);
        const unsigned storage = Field(pools, kVoices);
        const unsigned voice = storage + used * 8u;
        Field(pools, kVoicesUsed) = used + 1u;
        return voice;
    }

    void Construct(unsigned voice) {
        const unsigned layer = Field(owner_, kLayer);
        const unsigned pools = Field(owner_, kPools);
        NFSMixMap::BindInputRecords(
            static_cast<NFSMixMap*>(Pointer(pools)), reinterpret_cast<void**>(voice),
            reinterpret_cast<const unsigned*>(cursor_), layer, index_);
    }

    void PublishVoiceHeader(unsigned voice) {
        const unsigned pools = Field(owner_, kPools);
        const unsigned group = Field(pools, 0x3c);
        const unsigned packed = Field(cursor_);
        const unsigned built = (group << 8) |
            ((packed >> 16) & 0xe000u) | (packed & 0x0fff0000u) | index_;
        const unsigned firstBlock = Field(voice);
        Field(firstBlock, 4) = built;
        Field(Field(voice)) = cursor_;
        Field(Field(voice), 8) = 0;
        Field(Field(voice), 0x0c) = 0;
    }

    void SetAmplitude(unsigned voice) {
        const unsigned parameters = Field(cursor_, 4);
        int found;
        if ((parameters & 0x8000u) == 0) {
            const unsigned destination = Field(voice);
            Field(destination, 8) = parameters & kFullLevel;
            const unsigned freshBlock = Field(voice);
            const unsigned amount = Field(freshBlock, 8);
            found = Named<int(int)>(&Lookup_4e4120)(Signed(0u - amount));
        } else {
            found = Named<int(int)>(&Lookup_4e4120)(Signed(parameters | 0xffff0000u));
        }
        const unsigned destination = Field(voice);
        Field(destination, 0x0c) = kFullLevel - static_cast<unsigned>(found);
    }

    void PublishNoteLinks(unsigned voice) {
        const unsigned secondBlock = Field(voice, 4);
        Field(secondBlock, 8) = 0;
        Field(Field(voice, 4)) = interned_;
        Field(Field(voice, 4), 4) = shaped_;
    }

    unsigned owner_;
    unsigned block_ = 0;
    unsigned cursor_ = 0;
    unsigned index_ = 0;
    NotePacket packet_;
    unsigned interned_;
    unsigned shaped_;
};
}  // namespace

void NFS_THISCALL NFSMixMapState::CreateNoteMixVoices(NFSMixMapState* self) {
    NoteVoiceConstruction construction(reinterpret_cast<unsigned>(self));
    if (!construction.PublishDirectory()) return;
    do {
        construction.BuildVoice();
    } while (construction.AdvanceNote());
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004ea380, nfs::audio::NFSMixMapState::CreateNoteMixVoices);
NFS_DIAGNOSTIC_CODE(0x004ea380, nfs::audio::NFSMixMapState::CreateNoteMixVoices);
