// Arithmetic on a cursor element: missing reads are zero, missing writes skip.
// Whole public numeric blocks retain the accepted FP expressions and casts.
// The old C-cast replacement for _ftol (including exceptional-range/NaN limits)
// remains inherited; this ownership change does not resolve the 5.12 numeric gap.
#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {

// A cached scalar answers only index zero. Re-run this policy for every read
// and final write: resolving another cursor may change the collection backing it.
inline void* EntryCursor::ResolveArithmeticElement(EntryCursor* cursor, int index) {
    void* value = cursor->value;
    if (value == nullptr) {
        return CursorGetValuePtr(cursor, index);
    }
    return (index != 0) ? nullptr : value;
}

void EntryCursor::ScaleFloat(EntryCursor* cursor, int index, float factor) {
    float held = 0.0f;
    void* const read = ResolveArithmeticElement(cursor, index);
    if (read != nullptr) {
        held = *static_cast<const float*>(read);
    }
    const float scaled = held * factor;

    void* const write = ResolveArithmeticElement(cursor, index);
    if (write != nullptr) {
        *static_cast<float*>(write) = scaled;
    }
}

void EntryCursor::ScaleInteger(EntryCursor* cursor, int index, float factor) {
    int held = 0;
    void* const read = ResolveArithmeticElement(cursor, index);
    if (read != nullptr) {
        held = *static_cast<const int*>(read);
    }
    const int scaled = static_cast<int>(static_cast<float>(held) * factor);

    void* const write = ResolveArithmeticElement(cursor, index);
    if (write != nullptr) {
        *static_cast<int*>(write) = scaled;
    }
}

void EntryCursor::ScalePair(EntryCursor* cursor, int index, float factor) {
    float first = 0.0f;
    float second = 0.0f;
    void* const read = ResolveArithmeticElement(cursor, index);
    if (read != nullptr) {
        first = static_cast<const float*>(read)[0];
        second = static_cast<const float*>(read)[1];
    }
    const float scaled_first = first * factor;
    const float scaled_second = second * factor;

    void* const write = ResolveArithmeticElement(cursor, index);
    if (write != nullptr) {
        static_cast<float*>(write)[0] = scaled_first;
        static_cast<float*>(write)[1] = scaled_second;
    }
}

void EntryCursor::InterpolateFloat(
    EntryCursor* low, EntryCursor* high, int index, float amount, EntryCursor* out) {
    float first = 0.0f;
    void* const left = ResolveArithmeticElement(low, index);
    if (left != nullptr) {
        first = *static_cast<const float*>(left);
    }

    float second = 0.0f;
    void* const right = ResolveArithmeticElement(high, index);
    if (right != nullptr) {
        second = *static_cast<const float*>(right);
    }

    const float mixed = (1.0f - amount) * first + second * amount;

    void* const write = ResolveArithmeticElement(out, index);
    if (write != nullptr) {
        *static_cast<float*>(write) = mixed;
    }
}

void EntryCursor::InterpolateInteger(
    EntryCursor* low, EntryCursor* high, int index, float amount, EntryCursor* out) {
    int first = 0;
    void* const left = ResolveArithmeticElement(low, index);
    if (left != nullptr) {
        first = *static_cast<const int*>(left);
    }

    int second = 0;
    void* const right = ResolveArithmeticElement(high, index);
    if (right != nullptr) {
        second = *static_cast<const int*>(right);
    }

    const float mixed = (1.0f - amount) * static_cast<float>(first) +
                        static_cast<float>(second) * amount;

    void* const write = ResolveArithmeticElement(out, index);
    if (write != nullptr) {
        *static_cast<int*>(write) = static_cast<int>(mixed);
    }
}

void EntryCursor::InterpolatePair(
    EntryCursor* low, EntryCursor* high, int index, float amount, EntryCursor* out) {
    float low_first = 0.0f;
    float low_second = 0.0f;
    void* const left = ResolveArithmeticElement(low, index);
    if (left != nullptr) {
        low_first = static_cast<const float*>(left)[0];
        low_second = static_cast<const float*>(left)[1];
    }

    float high_first = 0.0f;
    float high_second = 0.0f;
    void* const right = ResolveArithmeticElement(high, index);
    if (right != nullptr) {
        high_first = static_cast<const float*>(right)[0];
        high_second = static_cast<const float*>(right)[1];
    }

    const float inverse = 1.0f - amount;
    const float mixed_first = low_first * inverse + high_first * amount;
    const float mixed_second = low_second * inverse + high_second * amount;

    void* const write = ResolveArithmeticElement(out, index);
    if (write != nullptr) {
        static_cast<float*>(write)[0] = mixed_first;
        static_cast<float*>(write)[1] = mixed_second;
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006761a0, nfs::attrib::EntryCursor::ScaleFloat);
NFS_DIAGNOSTIC_CODE(0x006761a0, nfs::attrib::EntryCursor::ScaleFloat);
NFS_BIND_CODE(0x00676210, nfs::attrib::EntryCursor::ScaleInteger);
NFS_DIAGNOSTIC_CODE(0x00676210, nfs::attrib::EntryCursor::ScaleInteger);
NFS_BIND_CODE(0x00672ca0, nfs::attrib::EntryCursor::ScalePair);
NFS_DIAGNOSTIC_CODE(0x00672ca0, nfs::attrib::EntryCursor::ScalePair);
NFS_BIND_CODE(0x00676280, nfs::attrib::EntryCursor::InterpolateFloat);
NFS_DIAGNOSTIC_CODE(0x00676280, nfs::attrib::EntryCursor::InterpolateFloat);
NFS_BIND_CODE(0x00676320, nfs::attrib::EntryCursor::InterpolateInteger);
NFS_DIAGNOSTIC_CODE(0x00676320, nfs::attrib::EntryCursor::InterpolateInteger);
NFS_BIND_CODE(0x00672bc0, nfs::attrib::EntryCursor::InterpolatePair);
NFS_DIAGNOSTIC_CODE(0x00672bc0, nfs::attrib::EntryCursor::InterpolatePair);
