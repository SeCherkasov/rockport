#include "core/original_data/shared/camera_support_tables.h"
#include "game/camera/controllers/camera_word_vector.h"

#include "core/hook.h"
#include "game/array/wordvector.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Existing providers: resize/reserve own their policy callbacks and storage.
namespace nfs::stl { void NFS_THISCALL Resize_47be50(void*, unsigned); }

namespace nfs::camera {
namespace {
using RawWord = unsigned __attribute__((may_alias));
volatile RawWord& Word(unsigned address) {
    return *reinterpret_cast<volatile RawWord*>(address);
}
unsigned WordDistance(unsigned first, unsigned last) {
    // Native SUB/SAR2: signed distance, then consumed as an unsigned count.
    return static_cast<unsigned>(static_cast<int>(last - first) >> 2);
}
void Reserve(CameraWordVector* vector, unsigned wanted) {
    array::WordVecReserve(reinterpret_cast<array::wordvecdetail::WordVec*>(vector), wanted);
}
using Growth = unsigned NFS_THISCALL(CameraWordVector*, unsigned);
Growth* GrowthPolicy(unsigned table) {
    return *reinterpret_cast<Growth* volatile*>(table + 12u);
}
struct CopyOperation {
    CameraWordVector* vector;
    const CameraWordVector* source;
    bool completed;
};
void FillCopy(void* payload) {
    auto& operation = *static_cast<CopyOperation*>(payload);
    operation.vector->CopyFrom(*operation.source);
    operation.completed = true;
}
void UnwindCopy(void* payload) {
    auto& operation = *static_cast<CopyOperation*>(payload);
    // Native arm0 calls only the base-table store, not a deallocation.
    if (!operation.completed) {
        operation.vector->table = NFS_AT(cameraWordArrayPolicyDispatch);
    }
}
} // namespace

unsigned CameraWordVector::End() const {
    const unsigned size = count;
    const unsigned begin = data;
    return begin + size * 4u;
}

void CameraWordVector::TrimTo(unsigned end) {
    // Each publication may alias the storage, so reread data after lowering size.
    if (End() == end) return;
    for (;;) {
        const unsigned size = count;
        const unsigned smaller = size - 1u;
        count = smaller;
        const unsigned begin = data;
        if (begin + smaller * 4u == end) return;
    }
}

void CameraWordVector::AppendFrom(unsigned source) {
    const unsigned size = count;
    const unsigned room = capacity;
    if (size >= room) {
        const unsigned callbacks = table;
        const unsigned wanted = size + 1u;
        const unsigned grown = GrowthPolicy(callbacks)(this, wanted);
        Reserve(this, grown);
    }
    const unsigned slot = End();
    if (slot != 0) {
        const unsigned value = Word(source);
        Word(slot) = value;
    }
    // The word store may itself have changed count.
    const unsigned freshCount = count;
    count = freshCount + 1u;
}

void CameraWordVector::AssignRange(unsigned first, unsigned last) {
    const unsigned oldData = data;
    const unsigned wanted = WordDistance(first, last);
    if (first == oldData) {
        stl::Resize_47be50(this, wanted);
        return;
    }

    const unsigned oldCapacity = capacity;
    if (wanted > oldCapacity) {
        const unsigned offset = WordDistance(oldData, first);
        if (static_cast<int>(offset) < 0 || offset >= oldCapacity) {
            const unsigned oldCount = count;
            if (static_cast<int>(oldCount) > 0) count = 0;
        }
        Reserve(this, wanted);
    }

    unsigned destination = data;
    const unsigned existingCount = count;
    unsigned existingEnd = destination + existingCount * 4u;
    while (destination != existingEnd && first != last) {
        const unsigned value = Word(first);
        Word(destination) = value;
        existingEnd = End();
        destination += 4u;
        first += 4u;
    }
    TrimTo(destination);
    while (first != last) {
        const unsigned source = first;
        first += 4u;
        AppendFrom(source);
    }
}

void CameraWordVector::CopyFrom(const CameraWordVector& source) {
    const unsigned first = source.data;
    const unsigned size = source.count;
    AssignRange(first, first + size * 4u);
}

CameraWordVector* CameraWordVector::CopyWithReply(const CameraWordVector& source) {
    CopyFrom(source);
    return this;
}

CameraWordVector* CameraWordVector::InitializeCopy(const CameraWordVector& source) {
    table = NFS_AT(rdata_00895028);
    data = 0;
    capacity = 0;
    count = 0;
    CopyOperation operation{this, &source, false};
    platform::RunWithRuntimeCleanup(FillCopy, UnwindCopy, &operation);
    return this;
}

void NFS_THISCALL AssignCameraWords(CameraWordVector* self, unsigned first, unsigned last) {
    self->AssignRange(first, last);
}
void NFS_THISCALL CopyCameraWords(CameraWordVector* self, const CameraWordVector* source) {
    self->CopyFrom(*source);
}
CameraWordVector* NFS_THISCALL CopyCameraWordsWithReply(CameraWordVector* self, const CameraWordVector* source) {
    return self->CopyWithReply(*source);
}
CameraWordVector* NFS_THISCALL InitializeCameraWordVectorCopy(CameraWordVector* self, const CameraWordVector* source) {
    // Native 485A1D captures the pointer before any destination publication.
    // The incoming pointer cell can itself be the destination's table word.
    __asm__ volatile("" : "+r"(source) : : "memory");
    return self->InitializeCopy(*source);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00480b10, nfs::camera::AssignCameraWords);
NFS_DIAGNOSTIC_CODE(0x00480b10, nfs::camera::AssignCameraWords);
NFS_BIND_CODE(0x00483ff0, nfs::camera::CopyCameraWords);
NFS_DIAGNOSTIC_CODE(0x00483ff0, nfs::camera::CopyCameraWords);
NFS_BIND_CODE(0x00484b50, nfs::camera::CopyCameraWordsWithReply);
NFS_DIAGNOSTIC_CODE(0x00484b50, nfs::camera::CopyCameraWordsWithReply);
NFS_BIND_CODE(0x00485a00, nfs::camera::InitializeCameraWordVectorCopy);
NFS_DIAGNOSTIC_CODE(0x00485a00, nfs::camera::InitializeCameraWordVectorCopy);
