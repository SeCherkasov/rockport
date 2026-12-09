#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/physics/articulation_binding.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"
#include <bit>
#include <cstddef>

namespace nfs::math {
void ComposeQuaternions(const float*, const float*, float*);
void MultiplyMatricesBuffered(const void*, const void*, void*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using HalfWord = unsigned short __attribute__((may_alias));

// Packed articulation records are shared with the model node hierarchy.
// The records themselves remain owned by the root's node table.
struct __attribute__((may_alias)) HitchNode {
    volatile short rotation[4];
    volatile short anchor[3];
    volatile unsigned char flagLow;
    volatile unsigned char roles;
    volatile short angleHeight;
    volatile short axisLength;
    unsigned char unk_14[2];
    volatile unsigned char childCount;
    unsigned char unk_17[7];
    volatile short firstChild;
    unsigned char unk_20[8];
    volatile unsigned key;
    unsigned char* volatile records;

    HitchNode* Child(unsigned index, unsigned count) const {
        unsigned char* child = nullptr;
        if (index < count) {
            const short first = firstChild;
            if (first >= 0) {
                child = records + (static_cast<int>(first) +
                                   static_cast<int>(index)) * 0x30 + 0x10;
            }
        }
        // The native lookup reads the returned record even when it is null.
        return reinterpret_cast<HitchNode*>(::nfs::Opaque(child));
    }

    HitchNode* Find(volatile Word* keyHome, unsigned selectedFlag) const {
        const unsigned count = childCount;
        if (count == 0) return nullptr;
        const unsigned wantedKey = *keyHome;
        for (unsigned index = 0; index < count; ++index) {
            HitchNode* const child = Child(index, count);
            if (child->key == wantedKey && (child->roles & selectedFlag) != 0) {
                return child;
            }
        }
        return nullptr;
    }
};
static_assert(offsetof(HitchNode, anchor) == 8);
static_assert(offsetof(HitchNode, flagLow) == 0xe);
static_assert(offsetof(HitchNode, angleHeight) == 0x10);
static_assert(offsetof(HitchNode, childCount) == 0x16);
static_assert(offsetof(HitchNode, firstChild) == 0x1e);
static_assert(offsetof(HitchNode, key) == 0x28);
static_assert(offsetof(HitchNode, records) == 0x2c);
static_assert(sizeof(HitchNode) == 0x30);

using Root = void* NFS_THISCALL(void*);
using Angle = long double(float, float);

float Round(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}
float Scale(short value, const volatile float* scale) {
    return Round(static_cast<long double>(value) * *scale);
}

struct HitchFrame {
    float words[16];

    void ReadOrientation(const HitchNode* child, const HitchNode* parent) {
        float childTurn[4];
        float parentTurn[4];
        float composed[4];
        const auto* scale = reinterpret_cast<const volatile float*>(NFS_AT(sharedSigned16NormalizationScale));
        for (unsigned i = 0; i < 4; ++i) {
            childTurn[i] = Scale(child->rotation[i], scale);
        }
        for (unsigned i = 0; i < 4; ++i) {
            parentTurn[i] = Scale(parent->rotation[i], scale);
        }
        math::ComposeQuaternions(childTurn, parentTurn, composed);
        ::nfs::math::QuaternionToAffine(composed, words);
        math::MultiplyMatricesBuffered(
            reinterpret_cast<const void*>(NFS_AT(bss_0092C718)), words, words);
    }
};
} // namespace

struct ArticulationRegistry::NamedHitch {
    void* owner;
    volatile Word* incoming;
    HitchNode* ownerNode;
    HitchNode* subjectNode;
    unsigned char* ownerList;
    unsigned char* subjectList;
    float subjectAnchor[3];
    float ownerAnchor[3];
    void* binding;

    static HitchNode* ReadRoot(void* body) {
        void* const table = *reinterpret_cast<void* volatile*>(body);
        Root* const root = *reinterpret_cast<Root* volatile*>(
            static_cast<unsigned char*>(table) + 4);
        return static_cast<HitchNode*>(root(body));
    }

    bool LocateNodes() {
        HitchNode* const ownerRoot = ReadRoot(owner);
        void* subject = reinterpret_cast<void*>(incoming[2]);
        asm volatile("" : "+r"(subject) : : "memory");
        HitchNode* const subjectRoot = ReadRoot(subject);
        if (ownerRoot == nullptr || subjectRoot == nullptr) return false;
        void* const ownerInterfaces = *reinterpret_cast<void* volatile*>(
            static_cast<unsigned char*>(owner) + 4);
        ownerList = static_cast<unsigned char*>(stl::SortedFindValue8(
            ownerInterfaces, CodeAddress(0x00622540u)));
        if (ownerList == nullptr) return false;
        void* const subjectInterfaces = *reinterpret_cast<void* volatile*>(
            static_cast<unsigned char*>(subject) + 4);
        subjectList = static_cast<unsigned char*>(stl::SortedFindValue8(
            subjectInterfaces, CodeAddress(0x00622540u)));
        if (subjectList == nullptr) return false;
        subjectNode = subjectRoot->Find(incoming + 3, 8);
        if (subjectNode == nullptr) return false;
        ownerNode = ownerRoot->Find(incoming + 1, 4);
        return ownerNode != nullptr;
    }

    bool PublishAnchorsAndCreate() {
        const auto* scale = reinterpret_cast<const volatile float*>(
            NFS_AT(earlySharedFloat0p001));
        for (unsigned i = 0; i < 3; ++i) {
            subjectAnchor[i] = Scale(subjectNode->anchor[i], scale);
        }
        ownerAnchor[0] = Scale(ownerNode->anchor[0], scale);
        ownerAnchor[1] = Scale(ownerNode->anchor[1], scale);
        const short last = ownerNode->anchor[2];
        Word* ownerOutput = reinterpret_cast<Word*>(incoming[4]);
        asm volatile("" : "+r"(ownerOutput) : : "memory");
        ownerAnchor[2] = Scale(last, scale);
        if (ownerOutput != nullptr) {
            ownerOutput[0] = std::bit_cast<unsigned>(ownerAnchor[0]);
            ownerOutput[1] = std::bit_cast<unsigned>(ownerAnchor[1]);
            ownerOutput[2] = std::bit_cast<unsigned>(ownerAnchor[2]);
        }
        Word* const subjectOutput = reinterpret_cast<Word*>(incoming[5]);
        if (subjectOutput != nullptr) {
            subjectOutput[0] = std::bit_cast<unsigned>(subjectAnchor[0]);
            subjectOutput[1] = std::bit_cast<unsigned>(subjectAnchor[1]);
            subjectOutput[2] = std::bit_cast<unsigned>(subjectAnchor[2]);
        }
        const unsigned flags = incoming[6];
        binding = ArticulationRegistry::Create(ownerList + 8, ownerAnchor,
                                               subjectList + 8, subjectAnchor,
                                               flags);
        return binding != nullptr;
    }

    static void PublishReferenceFrame() {
        auto* const frame = reinterpret_cast<volatile Word*>(NFS_AT(bss_0092C718));
        // Preserve the native publication sequence, including the interleaved rows.
        frame[0] = 0x3f800000u;
        frame[3] = 0;
        frame[1] = 0;
        frame[2] = 0;
        frame[6] = 0xbf800000u;
        frame[4] = 0;
        frame[5] = 0;
        frame[9] = 0x3f800000u;
        frame[7] = 0;
        frame[8] = 0;
        frame[12] = 0;
        frame[10] = 0;
        frame[11] = 0;
        frame[15] = 0x3f800000u;
        frame[13] = 0;
        frame[14] = 0;
    }

    HitchNode* FindPartner(const HitchNode* first) const {
        const unsigned count = subjectNode->childCount;
        for (unsigned i = 0; i < count; ++i) {
            HitchNode* const candidate = subjectNode->Child(i, count);
            if ((candidate->roles & 0x10) != 0 && candidate->key == first->key) {
                return candidate;
            }
        }
        return nullptr;
    }

    void ForwardConstraint(HitchNode* first, HitchNode* second) {
        const auto* scale = reinterpret_cast<const volatile float*>(
            NFS_AT(earlySharedFloat0p001));
        const float height = Scale(first->angleHeight, scale);
        const float firstLength = Scale(first->axisLength, scale);
        HitchFrame ownerFrame;
        ownerFrame.ReadOrientation(first, ownerNode);
        const float secondLength = Scale(second->axisLength, scale);
        HitchFrame subjectFrame;
        subjectFrame.ReadOrientation(second, subjectNode);
        const unsigned bits = *reinterpret_cast<volatile HalfWord*>(&first->flagLow);
        unsigned kind;
        if ((bits & 0x100) != 0) kind = 2;
        else if ((bits & 0x200) != 0) kind = 0;
        else return;

        const long double twice = static_cast<long double>(secondLength) + secondLength;
        float axis[3];
        for (unsigned i = 0; i < 3; ++i) {
            axis[i] = Round(static_cast<long double>(subjectFrame.words[8 + i]) * twice);
        }
        const float diameter = Round(static_cast<long double>(firstLength) + firstLength);
        const long double radians = ::nfs::CodeAt<Angle>(0x005cb5d0u)(height, diameter);
        const float angle = Round(radians * *reinterpret_cast<const volatile float*>(
            NFS_AT(sharedDegreesPerTurn)));
        const unsigned angleWord = std::bit_cast<unsigned>(angle);
        ArticulationRegistry::Forward(binding, ownerList + 8, ownerFrame.words,
                                      angleWord, angleWord, axis, kind);
    }

    unsigned char Run() {
        if (!LocateNodes() || !PublishAnchorsAndCreate()) return 0;
        PublishReferenceFrame();
        unsigned count = ownerNode->childCount;
        for (unsigned i = 0; i < count;) {
            HitchNode* const first = ownerNode->Child(i, count);
            if ((first->roles & 3) != 0) {
                HitchNode* const second = FindPartner(first);
                if (second != nullptr) ForwardConstraint(first, second);
            }
            ++i;
            count = ownerNode->childCount;
        }
        return 1;
    }

    static unsigned char __attribute__((noipa, force_align_arg_pointer))
    Enter(void* heldOwner, volatile Word* incoming) {
        NamedHitch operation;
        operation.owner = heldOwner;
        operation.incoming = incoming;
        return operation.Run();
    }
};

// Native cdecl7: hold S4 before the first callback, borrow the remaining
// actual homes for their later reads. Only AL is the public result.
unsigned char __attribute__((naked)) ArticulationRegistry::BuildNamedHitch(
    void*, unsigned, void*, unsigned, float*, float*, unsigned) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\t"
        "leal 4(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[enter]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : [enter] "i"(&NamedHitch::Enter) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x006718f0, nfs::car::ArticulationRegistry::BuildNamedHitch);
NFS_DIAGNOSTIC_CODE(0x006718f0, nfs::car::ArticulationRegistry::BuildNamedHitch);
