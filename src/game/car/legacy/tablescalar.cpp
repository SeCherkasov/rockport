#include "core/hook.h"
#include "core/original.h"

#include <cstddef>

namespace nfs::car {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x006679B0. Do the two pairs of words differ? The original builds the
// equality and then negates it through `sete`, and only al carries the answer.
bool NFS_THISCALL Differs_6679b0(const void* self, const void* other) {
    const bool same = At<unsigned>(self, 0x0) == At<unsigned>(other, 0x0) &&
                      At<unsigned>(self, 0x4) == At<unsigned>(other, 0x4);
    return !same;
}

// 0x00668EB0 and 0x00668EF0 -- the same fifty-one bytes but for one branch:
// the first asks whether +0x14 is below, the second whether it is above. Both
// fall back on the signed order of +0x04 when neither of the two tests fires,
// which is also the whole answer when the two +0x04 are equal.
bool PrecedesByLower_668eb0(const void* first, const void* second) {
    if (At<unsigned>(first, 0x4) != At<unsigned>(second, 0x4)) {
        if (At<unsigned>(first, 0x14) < At<unsigned>(second, 0x14)) {
            return true;
        }
        if (At<unsigned>(first, 0x8) > At<unsigned>(second, 0x8)) {
            return true;
        }
    }
    return static_cast<int>(At<unsigned>(first, 0x4)) <
           static_cast<int>(At<unsigned>(second, 0x4));
}

bool PrecedesByHigher_668ef0(const void* first, const void* second) {
    if (At<unsigned>(first, 0x4) != At<unsigned>(second, 0x4)) {
        if (At<unsigned>(first, 0x14) > At<unsigned>(second, 0x14)) {
            return true;
        }
        if (At<unsigned>(first, 0x8) > At<unsigned>(second, 0x8)) {
            return true;
        }
    }
    return static_cast<int>(At<unsigned>(first, 0x4)) <
           static_cast<int>(At<unsigned>(second, 0x4));
}

// 0x00668F30. The same order again, and on a tie at +0x04 the pair goes by
// +0x10: only an unset first before a second that says one.
bool PrecedesByStage_668f30(const void* first, const void* second) {
    if (At<unsigned>(second, 0x4) == At<unsigned>(first, 0x4)) {
        return At<unsigned>(first, 0x10) == 0u &&
               At<unsigned>(second, 0x10) == 1u;
    }
    return static_cast<int>(At<unsigned>(first, 0x4)) <
           static_cast<int>(At<unsigned>(second, 0x4));
}

namespace {
struct TuningLimit {
    float minimum;
    float maximum;
};
static_assert(sizeof(TuningLimit) == 8);
static_assert(offsetof(TuningLimit, maximum) == 4);

constexpr TuningLimit tuningLimits[] = {
    {-1.0f, 1.0f}, {-1.0f, 1.0f}, {-1.0f, 1.0f}, {-1.0f, 1.0f},
    {-1.0f, 1.0f}, {-1.0f, 1.0f}, {-1.0f, 1.0f}
};
constexpr unsigned tuningLimitCount = sizeof(tuningLimits) / sizeof(TuningLimit);
static_assert(sizeof(tuningLimits) == 0x38);

template <float TuningLimit::*Member, unsigned StockBase>
float ReadTuningLimit(unsigned index) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<const float*>(StockBase + index * sizeof(TuningLimit));
#else
    // Unsupported slider IDs keep the same neutral range as the stock rows.
    return tuningLimits[index < tuningLimitCount ? index : 0].*Member;
#endif
}
} // namespace

float TuningMinimum(unsigned index) {
    return ReadTuningLimit<&TuningLimit::minimum, 0x008a9350u>(index);
}

float TuningMaximum(unsigned index) {
    return ReadTuningLimit<&TuningLimit::maximum, 0x008a9354u>(index);
}

// 0x006709E0. Order two by the scalar at +0xE4 and, when it ties, by the word
// at +0x34. See the note at the head of the file for the two coprocessor
// masks: an unordered pair reaches the tie-break, which is what both plain
// comparisons give here.
bool PrecedesByScore_6709e0(const void* first, const void* second) {
    if (At<float>(first, 0xe4) > At<float>(second, 0xe4)) {
        return true;
    }
    if (At<float>(first, 0xe4) < At<float>(second, 0xe4)) {
        return false;
    }
    return At<unsigned>(first, 0x34) < At<unsigned>(second, 0x34);
}

// 0x006721C0. Walk the ring of 0x108-byte records backwards from the cursor at
// +0x04 for the key at +0x14 of a record, and answer the record's own base at
// +0x10. A negative cursor wraps by the capacity at +0x0C.
void* NFS_THISCALL FindRecent_6721c0(void* self, unsigned key) {
    const int count = At<int>(self, 0x0);
    int cursor = At<int>(self, 0x4);
    for (int step = 0; step < count; ++step, --cursor) {
        int index = cursor;
        if (index < 0) {
            index += At<int>(self, 0xc);
        }
        unsigned char* const record =
            static_cast<unsigned char*>(self) + index * 0x108 + 0x10;
        if (*reinterpret_cast<unsigned*>(record + 4) == key) {
            return record;
        }
    }
    return nullptr;
}

// 0x00672B90. Tell each of the occupied 0x40-strided slots from +0x48 where
// its owner lives, which is 0x38 back from the slot. The count is the signed
// half-word at +0x0C and is read again on every turn.
void NFS_THISCALL RebindOwners_672b90(void* self) {
    unsigned char* slot = static_cast<unsigned char*>(self) + 0x48;
    for (int index = 0; index < At<short>(self, 0xc); ++index) {
        void* const target = *reinterpret_cast<void**>(slot);
        if (target != nullptr) {
            At<unsigned char*>(target, 0xf0) = slot - 0x38;
        }
        slot += 0x40;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006679b0, nfs::car::Differs_6679b0);
NFS_DIAGNOSTIC_CODE(0x006679b0, nfs::car::Differs_6679b0);
NFS_BIND_CODE(0x00668eb0, nfs::car::PrecedesByLower_668eb0);
NFS_DIAGNOSTIC_CODE(0x00668eb0, nfs::car::PrecedesByLower_668eb0);
NFS_BIND_CODE(0x00668ef0, nfs::car::PrecedesByHigher_668ef0);
NFS_DIAGNOSTIC_CODE(0x00668ef0, nfs::car::PrecedesByHigher_668ef0);
NFS_BIND_CODE(0x00668f30, nfs::car::PrecedesByStage_668f30);
NFS_DIAGNOSTIC_CODE(0x00668f30, nfs::car::PrecedesByStage_668f30);
NFS_BIND_CODE(0x0066ca10, nfs::car::TuningMinimum);
NFS_DIAGNOSTIC_CODE(0x0066ca10, nfs::car::TuningMinimum);
NFS_BIND_CODE(0x0066ca20, nfs::car::TuningMaximum);
NFS_DIAGNOSTIC_CODE(0x0066ca20, nfs::car::TuningMaximum);
NFS_BIND_CODE(0x006709e0, nfs::car::PrecedesByScore_6709e0);
NFS_DIAGNOSTIC_CODE(0x006709e0, nfs::car::PrecedesByScore_6709e0);
NFS_BIND_CODE(0x006721c0, nfs::car::FindRecent_6721c0);
NFS_DIAGNOSTIC_CODE(0x006721c0, nfs::car::FindRecent_6721c0);
NFS_BIND_CODE(0x00672b90, nfs::car::RebindOwners_672b90);
NFS_DIAGNOSTIC_CODE(0x00672b90, nfs::car::RebindOwners_672b90);
