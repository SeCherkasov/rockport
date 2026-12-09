#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::camera {

// Four-word storage shared by the camera registry and its local snapshots.
// Addresses and counts stay unsigned so range arithmetic wraps as on x86.
struct __attribute__((may_alias)) CameraWordVector {
    volatile unsigned table;
    volatile unsigned data;
    volatile unsigned capacity;
    volatile unsigned count;

    void AssignRange(unsigned first, unsigned last);
    void CopyFrom(const CameraWordVector& source);
    CameraWordVector* CopyWithReply(const CameraWordVector& source);
    CameraWordVector* InitializeCopy(const CameraWordVector& source);
    CameraWordVector* __attribute__((force_align_arg_pointer))
    InitializeDerivedCopy(const CameraWordVector& source, unsigned derivedTable);

private:
    unsigned End() const;
    void TrimTo(unsigned end);
    void AppendFrom(unsigned source);
};
static_assert(sizeof(CameraWordVector) == 0x10);
static_assert(offsetof(CameraWordVector, table) == 0);
static_assert(offsetof(CameraWordVector, data) == 4);
static_assert(offsetof(CameraWordVector, capacity) == 8);
static_assert(offsetof(CameraWordVector, count) == 12);

void NFS_THISCALL AssignCameraWords(CameraWordVector*, unsigned first, unsigned last);
void NFS_THISCALL CopyCameraWords(CameraWordVector*, const CameraWordVector*);
CameraWordVector* NFS_THISCALL CopyCameraWordsWithReply(CameraWordVector*, const CameraWordVector*);
CameraWordVector* NFS_THISCALL InitializeCameraWordVectorCopy(CameraWordVector*, const CameraWordVector*);

} // namespace nfs::camera
