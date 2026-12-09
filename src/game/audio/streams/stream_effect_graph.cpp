#include "game/audio/formats/packed_integer.h"
#include "game/audio/streams/stream_effect_graph.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/mixer/cached_signal_stage.h"
#include "game/audio/mixer/dual_cutoff_filter_stage.h"
#include "game/audio/mixer/feedback_delay_line.h"
#include "game/audio/mixer/gain_signal_stage.h"
#include "game/audio/mixer/one_pole_filter_stage.h"
#include "game/audio/mixer/ratio_filter_stage.h"
#include "game/audio/mixer/resonator_stage.h"
#include "game/audio/mixer/single_cutoff_filter_stage.h"
#include "game/audio/mixer/summing_signal_stage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

#include <bit>

namespace nfs::audio {
int ResetNode_824491(void*);
void ZeroFill_822050(void*, int);
int LinkPorts_8245d4(unsigned char*, unsigned char*, int, int);
}
namespace nfs::math {
void StoreRatioAndComplement(void*, const int*);
}
namespace nfs::video {
unsigned LookupTriple_820d85(int, int, int);
}

namespace nfs::audio {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> T* Address(unsigned word) {
    return reinterpret_cast<T*>(word);
}
unsigned Bits(int value) { return std::bit_cast<unsigned>(value); }
int Signed(unsigned value) { return std::bit_cast<int>(value); }

// All address arithmetic is the original wrapping 32-bit arithmetic, including
// malformed negative counts/indices. The record's pointer tables remain fresh.
void* volatile& PointerCell(void** table, unsigned byteOffset) {
    return *reinterpret_cast<void* volatile*>(reinterpret_cast<unsigned>(table) + byteOffset);
}
unsigned TableWord(unsigned base, unsigned kind) {
    return Global<unsigned>(base + kind * 4u);
}

class PackedEffectDescription {
public:
    explicit PackedEffectDescription(const unsigned char* bytes) : bytes_(bytes) {}
    unsigned Kind() const { return *static_cast<const volatile unsigned char*>(bytes_); }
    unsigned Routing() const { return *static_cast<const volatile unsigned char*>(bytes_ + 1); }
    int Word(unsigned offset) const { return ReadSignedBigEndian(bytes_ + offset, 2); }
    void Advance() {
        bytes_ = Address<const unsigned char>(reinterpret_cast<unsigned>(bytes_) +
                                             TableWord(NFS_AT(data_0090C568), Kind()));
    }
private:
    const unsigned char* bytes_;
};

// The two port words remain pending while the target index is read; the target
// node is then pending while the source index is read. Link's packet remains
// pending through the next count read. This also publishes the increment into
// the original fourth formal before that read (821466..8214A6).
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int ConnectAndReadCount(StreamEffectRecord* record, const unsigned char* link,
                        const unsigned char* countField, volatile unsigned* incoming) {
    int count;
    asm volatile("mov %[record],%%esi\n\tmov %[link],%%edi\n\t"
                 "mov %[incoming],%%ebx\n\tmovzbl 9(%%edi),%%eax\n\tpush %%eax\n\t"
                 "movzbl 8(%%edi),%%eax\n\tpush %%eax\n\tlea 4(%%edi),%%eax\n\t"
                 "push $4\n\tpush %%eax\n\tcall %P[read]\n\tadd $8,%%esp\n\t"
                 "mov 0x3c(%%esi),%%ecx\n\tpush (%%ecx,%%eax,4)\n\t"
                 "push $4\n\tpush %%edi\n\tcall %P[read]\n\tadd $8,%%esp\n\t"
                 "mov 0x3c(%%esi),%%ecx\n\tpush (%%ecx,%%eax,4)\n\t"
                 "call %P[connect]\n\tpush $4\n\tadd $12,%%edi\n\t"
                 "incl 12(%%ebx)\n\tpush %[countField]\n\tcall %P[read]\n\tadd $24,%%esp"
                 : "=a"(count)
                 : [record] "m"(record), [link] "m"(link),
                   [incoming] "m"(incoming), [countField] "m"(countField),
                   [read] "i"(&ReadSignedBigEndian),
                   [connect] "i"(&LinkPorts_8245d4)
                 : "ebx", "esi", "edi", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return count;
}

class GraphConstruction {
public:
    explicit GraphConstruction(volatile unsigned* incoming) : incoming_(incoming) {}

    void Build() {
        void* const routes = AudioRecordArena::Allocate(0x1c);
        // Native takes its first record-pointer read only after allocation.
        record_ = Address<StreamEffectRecord>(incoming_[3]);
        State().channelRoutes = static_cast<void**>(routes);
        ZeroFill_822050(routes, 0x1c);
        lastChannel_ = Bits(State().activeChannelCount) - 1u;
        const int count = ReadCount(0x0c);
        void* const nodes = AudioRecordArena::Allocate(Bits(count) * 4u);
        incoming_[3] = 0;
        State().nodes = static_cast<void**>(nodes);
        BuildNodes(count);
        ConnectNodes();
        PreparePlayback();
    }

private:
    volatile StreamEffectRecord& State() const { return *record_; }
    const unsigned char* CountField(unsigned offset) const {
        return Address<const unsigned char>(reinterpret_cast<unsigned>(record_) +
                                            lastChannel_ * 4u + offset);
    }
    int ReadCount(unsigned offset) const {
        return ReadSignedBigEndian(CountField(offset), 4);
    }
    unsigned Rate() const { return incoming_[0] << 8; }
    void* Node(unsigned byteOffset) const { return PointerCell(State().nodes, byteOffset); }

    void BuildNodes(int count) {
        PackedEffectDescription description(Global<const unsigned char*>(NFS_AT(bss_009C2304)));
        if (count <= 0) return;
        do {
            const unsigned offset = incoming_[3] * 4u;
            void* const node = AudioRecordArena::Allocate(
                TableWord(NFS_AT(data_0090C540), description.Kind()));
            PointerCell(State().nodes, offset) = node;
            const int bytes = Signed(TableWord(NFS_AT(data_0090C540), description.Kind()));
            ZeroFill_822050(Node(offset), bytes);
            ZeroFill_822050(parameters_, sizeof parameters_);
            ConfigureNode(description, offset);
            RouteNode(description, offset);
            description.Advance();
            incoming_[3] = incoming_[3] + 1u;
        } while (Signed(incoming_[3]) < count);
    }

    void ConfigureNode(const PackedEffectDescription& description, unsigned offset) {
        const unsigned kind = description.Kind();
        if (kind == 0) { ResetNode_824491(Node(offset)); return; }
        if (kind == 8) {
            SummingSignalStage::Initialize(static_cast<SummingSignalState*>(Node(offset)));
            return;
        }
        if (kind == 9) {
            CachedSignalStage::Initialize(static_cast<CachedSignalState*>(Node(offset)));
            return;
        }
        if (kind > 9) return;
        void* const node = Node(offset); // held through packed reads and initialization
        switch (kind) {
        case 1:
            parameters_[0] = Signed(Bits(description.Word(4)) << 8);
            parameters_[1] = Signed(Rate());
            parameters_[2] = description.Word(6);
            OnePoleFilterStage::Initialize(static_cast<OnePoleFilterState*>(node));
            math::StoreRatioAndComplement(node, parameters_);
            break;
        case 2:
            parameters_[0] = Signed(Bits(description.Word(2)) << 8);
            parameters_[1] = Signed(Rate());
            SingleCutoffFilterStage::Initialize(static_cast<SingleCutoffFilterState*>(node));
            SingleCutoffFilterStage::Configure(static_cast<SingleCutoffFilterState*>(node), parameters_);
            break;
        case 3:
            parameters_[0] = Signed(Bits(description.Word(2)) << 8);
            parameters_[1] = Signed(Rate());
            RatioFilterStage::Initialize(static_cast<RatioFilterState*>(node));
            RatioFilterStage::Configure(static_cast<RatioFilterState*>(node), parameters_);
            break;
        case 4:
            parameters_[0] = Signed(Bits(description.Word(4)) << 8);
            parameters_[1] = Signed(Bits(description.Word(6)) << 8);
            parameters_[2] = Signed(Rate());
            DualCutoffFilterStage::Initialize(static_cast<DualCutoffFilterState*>(node));
            DualCutoffFilterStage::Configure(static_cast<DualCutoffFilterState*>(node), parameters_);
            break;
        case 5:
            parameters_[0] = Signed(Bits(description.Word(2)) << 8);
            parameters_[1] = Signed(Rate());
            parameters_[2] = Signed(Bits(description.Word(4)) << 8);
            parameters_[3] = description.Word(6);
            ResonatorStage::Initialize(static_cast<ResonatorState*>(node));
            ResonatorStage::Configure(static_cast<ResonatorState*>(node), parameters_);
            break;
        case 6:
            parameters_[0] = description.Word(2);
            GainSignalStage::Initialize(static_cast<GainSignalState*>(node));
            GainSignalStage::Configure(static_cast<GainSignalState*>(node), parameters_);
            break;
        case 7:
            parameters_[0] = description.Word(2);
            parameters_[1] = Signed(Rate());
            parameters_[2] = Signed(Bits(description.Word(4)) << 8);
            FeedbackDelayLine::Construct(static_cast<FeedbackDelayState*>(node));
            FeedbackDelayLine::Configure(static_cast<FeedbackDelayState*>(node),
                                         reinterpret_cast<const unsigned*>(parameters_));
            break;
        }
    }

    void RouteNode(const PackedEffectDescription& description, unsigned offset) {
        const unsigned routing = description.Routing();
        if (routing == 0) return;
        const bool cached = description.Kind() == 9;
        void** const nodes = State().nodes;
        const int mode = Global<unsigned char>(NFS_AT(bss_009C2319));
        const int channels = State().activeChannelCount;
        const unsigned slot = video::LookupTriple_820d85(
            channels, mode, static_cast<int>(cached ? routing & 15u : routing));
        if (cached) {
            void** const routes = State().channelRoutes;
            PointerCell(routes, slot * 4u) = PointerCell(nodes, offset);
            void** const again = State().nodes;
            const int highMode = Global<unsigned char>(NFS_AT(bss_009C2319));
            const int highChannels = State().activeChannelCount;
            const unsigned high = video::LookupTriple_820d85(
                highChannels, highMode, static_cast<int>(routing >> 4));
            void* const node = PointerCell(again, offset);
            PointerCell(State().channelRoutes, high * 4u) = node;
        } else {
            void* const node = PointerCell(nodes, offset);
            PointerCell(State().channelRoutes, slot * 4u) = node;
        }
    }

    void ConnectNodes() {
        const unsigned char* link = Global<const unsigned char*>(NFS_AT(bss_009C2300));
        incoming_[3] = 0;
        const unsigned char* const field = CountField(0x24);
        int count = ReadSignedBigEndian(field, 4);
        if (count <= 0) return;
        do {
            count = ConnectAndReadCount(record_, link, field, incoming_);
            link = Address<const unsigned char>(reinterpret_cast<unsigned>(link) + 12u);
        } while (Signed(incoming_[3]) < count);
    }

    void PreparePlayback() {
        const unsigned scratch = incoming_[2];
        void** const buffers = Global<void**>(NFS_AT(bss_009C22F4));
        Global<unsigned>(NFS_AT(bss_009C22F8)) = 0xbb8;
        ZeroFill_822050(PointerCell(buffers, scratch * 4u), 0x400);
        PackedEffectDescription walk(Global<const unsigned char*>(NFS_AT(bss_009C2304)));
        State().stagesBeforeSource = 0;
        while (walk.Kind() != 0) {
            walk.Advance();
            State().stagesBeforeSource = State().stagesBeforeSource + 1u;
        }
        for (unsigned channel = 0; channel < 6; ++channel) {
            State().channelGain[channel] = 1.0f;
            State().targetGain[channel] = 1.0f;
        }
        State().cursor = 0;
    }

    volatile unsigned* incoming_;
    StreamEffectRecord* record_;
    unsigned lastChannel_;
    int parameters_[4];
};
} // namespace

void StreamEffectGraphBuilder::BuildIncoming(volatile unsigned* incoming) {
    GraphConstruction(incoming).Build();
}

__attribute__((naked))
void StreamEffectGraphBuilder::Build(unsigned, const void*, int, StreamEffectRecord*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[build]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [build] "i"(&BuildIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00821108, nfs::audio::StreamEffectGraphBuilder::Build);
NFS_DIAGNOSTIC_CODE(0x00821108, nfs::audio::StreamEffectGraphBuilder::Build);
