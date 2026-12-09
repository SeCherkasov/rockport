#pragma once
#include "core/original.h"
#include "game/math/calculation.h"
namespace nfs::math {
// Borrowed flat float records; explicit float stores retain binary32 boundaries.
void Add4IntoFirstArgument(float* result, const float* left,
                           const float* right);
void Subtract4IntoFirstArgument(float* result, const float* left,
                                const float* right);
void Add4Loose(float* result, const float* left, const float* right);
void Subtract4Loose(float* result, const float* left, const float* right);
void Multiply4Loose(float* result, const float* left, const float* right);
float* Scale4LooseTail(float* result, const float* source, float scale);
float* NFS_THISCALL Add4OfSelf(const float* self, float* result,
                               const float* other);
float* NFS_THISCALL Subtract4OfSelf(const float* self, float* result,
                                    const float* other);
void ScaleAddInto4(float* accumulator, const float* source, float scale);
void MultiplyAddThrough(const float* base, const float* direction, float scale,
                        const float* bias, float* result);
void NFS_THISCALL AddIntoPositionAndTotal(void* self, const float* source);
void TransformXZLessTranslation(const float* point, const float* matrix,
                                float* result);
void TransformByRows(const float* vector, const float* matrix, float* result);
void bRotateVector(float* result, const float* matrix,
                        const float* vector);
void ScaleMatrixRows(float* matrix, const float* scale);
void NFS_THISCALL TransposeInPlace(float* matrix);
void MakeRotationAboutZ(float* matrix, float turns);
void MakeRotationAboutY(float* matrix, float turns);
void MakeRotationAboutX(float* matrix, float turns);
void AxisAngleToQuaternion(const float* axis, float angle, float* result);
void NFS_THISCALL AxisAngleToUnitQuaternion(float* self, const float* axis,
                                            float turns);
void NFS_REGPARM3 SpinProductForward(const float* first, float* second,
                                     const float* third);
void NFS_REGPARM3 SpinProductReverse(const float* first, float* second,
                                     const float* third);
void NFS_REGPARM3 MixThreeInPlace(float* first, float* second, float* third);
Calculation Distance4(const float* left, const float* right);
void ScaleToFourth(const float* source, float* result);
void NormaliseInto(const float* source, float* result);
void DifferenceAndInverseSquare(const float* base, const float* point,
                                float* inverse, float* difference);
void NFS_THISCALL StoreInertiaDiagonal(float* self, float mass, float x,
                                       float y, float z);
void NFS_THISCALL StoreInertiaDiagonalTwelfth(float* self, float mass, float x,
                                              float y, float z);
void NFS_THISCALL MidpointOfStoredPair(const float* self, float* result);
void NFS_THISCALL SelectTripleByFlags(void* self, float* result,
                                      unsigned flags);
void NFS_THISCALL UnpackFourShorts(const short* self, float* result);
void NFS_THISCALL UnpackThreeMillimetres(const short* self, float* result);
void NFS_THISCALL UnpackStridedShorts(const short* self, float* result,
                                      unsigned index);
void NFS_STDCALL UnpackBytesScaled(const void* self, const unsigned char* source,
                       unsigned index, float* result);
void NFS_STDCALL UnpackShortsScaled(const void* self, const unsigned short* source,
                        float* result);
void NFS_STDCALL UnpackSignedShortsScaled(const void* self, const short* source,
                              float* result);
void SubtractFromEach(int count, const float* source, const float* value,
                      float* result);
void AddToEach(int count, const float* source, const float* value,
               float* result);
void ScaleEach(int count, const float* source, float scale, float* result);
void ScaleEachKeepingFourth(int count, const float* source, float scale,
                            float* result);
void DotEachWith(int count, const float* source, const float* vector,
                 float* result);
int PointInsideSphere(const float* point, const void* sphere);
int PointsWithinRadius2D(float x, float y, float otherX, float otherY,
                         float radius);
int ComponentsWithinTolerance3(const float* left, const float* right,
                               float tolerance);
int ComponentsWithinTolerance2(const float* left, const float* right, float tolerance);
bool ComponentsUnderTolerance3(const float* left, const float* right,
                               float tolerance);
int NFS_THISCALL PointInsideBox(const void* self, float x, float y, float z);
int NFS_THISCALL BoxInsideBox(const void* self, const void* other);
int NFS_THISCALL BoxesCross(const void* self, const void* other);
int RangeContainsRange(const float* low, const float* high,
                       const float* otherLow, const float* otherHigh);
int RangesOverlap(const float* low, const float* high, const float* otherLow,
                  const float* otherHigh);
int PointInsideGrownRange(const float* low, const float* high,
                          const float* point, float margin);
bool NFS_THISCALL RectangleOverlaps(const void* self, const float* other);
int PlaneSideIsPositive(const float* plane, const float* point);
bool NFS_THISCALL SegmentNotOpposed(const void* self, const float* pair);
int TurnIsNotLeft(void* const* table, unsigned first, unsigned second,
                  unsigned third);
void StoreRatioAndComplement(void* self, const int* source);
void ToViewSpace(const float* point, float* result, const void* view);
void OrderTwoPairs(float* record);
void CrossIntoFirst(float*, const float*, const float*);
float* CrossIntoLast(const float*, const float*, float*);
void CrossIntoLastSwapped(const float*, const float*, float*);
float* NFS_THISCALL CrossOfSelf(const float*, float*, const float*);
float* CrossThroughLocals(float*, const float*, const float*);
Calculation DistanceToPoint3(const float* stored, const float* point);
void UnpackTwoAnglesScaled(const unsigned short*, float*, float*, float scale);
void PublishUnitShift(unsigned shift);
int VisibleStateForPlanes(const float* planes, const float* point);
void ScaleAddTriple(float* accumulator, const float* direction, float scale);
} // namespace nfs::math
