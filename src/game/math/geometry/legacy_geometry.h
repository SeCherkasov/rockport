#pragma once

#include "game/math/calculation.h"

#if defined(__i386__)
#define NFS_MATH_THISCALL __attribute__((thiscall))
#define NFS_MATH_STDCALL __attribute__((stdcall))
#define NFS_MATH_REGPARM3 __attribute__((regparm(3)))
#define NFS_MATH_REGPARM2 __attribute__((regparm(2)))
#else
#define NFS_MATH_THISCALL
#define NFS_MATH_STDCALL
#define NFS_MATH_REGPARM3
#define NFS_MATH_REGPARM2
#endif

namespace nfs::math {

void NFS_MATH_THISCALL PublishClampedTriple(void* self, float value);

Calculation InterpolateKeyedValues(const float* table, int count, float key);

Calculation InterpolateTrailingKeyValues(const float* table, int count, float key);

struct __attribute__((may_alias)) KeyedFloatTableView {
    const float* values;
    int count;
};

// Native geometry algorithms shared by the i686 entries and AMD64 modules.
// Matrix/point records retain their binary32 word layout; pointer-bearing
// keyed tables place their count after a native pointer.
void GrowRange2D(float* low, float* high, const float* point, float margin);

void NFS_MATH_STDCALL TriangleNormal(const float* first, const float* origin,
                                const float* second, float* result);

void GrowBoxCorners(float* low, float* high, const float* point);

void NFS_MATH_THISCALL InvertRigidTransform(const void* self, float* result);

void ComposeTransform(void* result, const void* rows, const float* translation);

bool ClipRayAgainstSlab(float* nearOut, float* farOut, const float* plane,
                        const float* origin, const float* direction);

Calculation NFS_MATH_THISCALL InterpolateKeyedTable(const void* self, float key);

Calculation NFS_MATH_THISCALL InterpolateTrailingKeyTable(const void* self,
                                                     float key);

bool PointInsideQuadXZ(const float* point, const float* first,
                       const float* second, const float* third,
                       const float* fourth);

float* ComputeBoxInertia(float* result, float mass, float halfFirst,
                         float halfSecond, float halfThird,
                         const float* scale);

void GrowBoxBySphere(float* low, float* high, const float* centre,
                     float radius);

void CrossVectorWithRows(void* result, const void* vector, const void* rows);

void CarryFourThroughMatrix(const void* source, const void* matrix,
                            void* destination);

Calculation bGetPolyArea(const void* points, int count);

Calculation NFS_MATH_REGPARM3 MatrixDeterminant(const void* matrix);

void* NFS_MATH_THISCALL BoundThreePointsXZ(void* result, const void* first,
                                      const void* second, const void* third);

Calculation MatrixDeterminantStacked(const void* matrix);

bool IntersectSegmentWithPlane(const void* planePoint, const void* segmentEnd,
                               const void* segmentStart, const void* normal,
                               void* crossing, void* parameter);

void* NFS_MATH_THISCALL TransposePackedShortsScaled(const void* self,
                                               void* result);

Calculation NFS_MATH_THISCALL SquaredDistanceToSpanXZ(const void* self,
                                                 const void* point);

void BoundPointArray(const void* points, unsigned count, void* lowest,
                     void* highest);

void* BlendFourAndNormalize(float amount, const void* first, const void* second,
                           void* result);

void MultiplyFourByMatrix(const void* source, const void* matrix,
                          void* destination);

void NFS_MATH_THISCALL CarryPointsThroughAffine(const void* self, unsigned count,
                                           void* source, void* destination);

void NFS_MATH_THISCALL CarryStridedPointsThroughAffine(const void* self,
                                                  unsigned count, void* source,
                                                  unsigned sourceStride,
                                                  void* destination,
                                                  unsigned destinationStride);

void MultiplyThreeByThree(const void* first, const void* second, void* result);

void RotatePoint(const float* point, const void* matrix, float* result);

void MergeRange2D(float* low, float* high, const float* otherLow,
                  const float* otherHigh);

void LerpFourAndThree(const float* firstFrom, const float* firstTo,
                      const float* secondFrom, const float* secondTo,
                      float fraction, float* firstResult,
                      float* secondResult);

void NormaliseFourIntoThree(float* result, const float* source);

void FillTransformedPoints(int count, const float* point, const void* matrix,
                           const float* offset, void* result,
                           unsigned stride);

Calculation fDeterminant(const void* rows);

float NFS_MATH_THISCALL SmallestPositiveInRow(const void* self, int row);

float NFS_MATH_THISCALL LargestPositiveInRow(const void* self, int row);

void InvertAffine(void* result, const void* source);

void UntranslateAndRotate(const float* point, const void* matrix,
                          float* result);

void MergeRangeWithPoint2D(float* low, float* high, const float* point);

void ScaleAndAccumulate(int count, float scale, const float* source,
                        float* destination);

int PointInsideGrownBox(const float* low, const float* high,
                        const float* point, float margin);

bool NFS_MATH_THISCALL SegmentInsideSphere(const void* self, const float* ends);

void NormaliseThreeScaled(float* result, const float* source, float scale);

void ClosestPointOnLineXZ(const float* point, const float* origin,
                          const float* target, float* result);

Calculation LargestOverhang2D(const float* first, const float* second,
                              const float* point);

void ConvertShortsToFloats(int count, const short* source,
                           float* destination);

bool NFS_MATH_STDCALL SphereOverlapsColumn(const float* point, float radius,
                                      const void* body);

bool NFS_MATH_STDCALL ExtentsOverlapColumn(const float* point, float radius,
                                      float above, float below,
                                      const void* body);

void GuardedDifferenceAndInverseSquare(const float* from, const float* to,
                                float* inverse, float* difference);

void GuardedPlanarDifferenceAndInverseSquare(const float* from, const float* to,
                                      float* inverse, float* difference);

void AccumulateScaledPlanarRows(float* destination, const float* source,
                                float scale);

struct __attribute__((may_alias)) PointPairDelta {
    float* first;
    float* second;
    const float* delta;
};

void NFS_MATH_THISCALL AdvanceBothPointsAlongDelta(void* self, float step);

int BoxContainsBox(const float* low, const float* high, const float* innerLow,
                   const float* innerHigh);

int BoxesOverlap(const float* low, const float* high, const float* otherLow,
                 const float* otherHigh);

Calculation MapBetweenBounds(float low, float high, float first, float second,
                             float value);

bool FieldPairWithinTolerance(const void* first, int firstIndex,
                              const void* second, int secondIndex);

void NormalisePlanarScaled(float* result, const float* source, float scale);

float ProjectionFractionOnSegment(const float* point, const void* segment);

void NormalisePlanar(float* result, const float* source);

float AngleBetweenVectors(const float* first, const float* second);

void RotateThroughSquareMatrix(int count, const float* source,
                               const void* matrix, float* result);

int FourComponentsWithinTolerance(const float* first, const float* second,
                                  float tolerance);

bool NFS_MATH_THISCALL PointInsideSixPlanes(const void* self, const void* sphere);

bool PointInsideSpannedBox(float x, float y, const float* corner,
                           const float* span);

void NormaliseSum(float* result, const float* first, const float* second);

float SquaredDistanceToLine(const float* point, const float* origin,
                            const float* target);

void PerpendicularToLargestAxis(const float* source, float* result);

void ScaleSixteenFields(float* values, float scale);

void NFS_MATH_THISCALL TransformPointsStrided(const void* matrix, int count,
                                         const void* source, int sourceStride,
                                         void* destination,
                                         int destinationStride);

void PermuteMatrixAxes(float* destination, const float* source);

void NFS_MATH_THISCALL TransformFourVectors(const void* matrix, int count,
                                       const float* source,
                                       float* destination);

void MergeRangeWithRange(float* low, float* high, const float* otherLow,
                         const float* otherHigh);

void NFS_MATH_THISCALL TransformPointsStridedToFour(const void* matrix, int count,
                                               const void* source,
                                               int sourceStride,
                                               void* destination,
                                               int destinationStride);

void NFS_MATH_REGPARM3 LerpFourAndNormalise(const float* from, const float* to,
                                       float* result, float fraction);

void NFS_MATH_THISCALL RotateVectorByMatrix(const void* matrix, const float* source,
                                       float* destination);

void AccumulateFourthTimesVector(const void* rows, const float* vector,
                                 float* result);

void NFS_MATH_THISCALL TransformPointByMatrix(const void* matrix,
                                         const float* source,
                                         float* destination);

void TransformPointThroughMatrix(const float* source, const void* matrix,
                                 float* destination);

Calculation LargestGapEitherSide(const float* upper, const float* lower,
                                 const float* middle);

void MakeIdentity4x4(float* matrix);

void AddScaledToEach(int count, const float* source, const float* value,
                     float* result);

bool PointInsideOutline(const float* point, int count, const unsigned* indices,
                        const void* vertices);

bool PointInsideTriangle(const float* point, const float* first,
                         const float* second, const float* third);

void ClosestPointOnLine(const float* point, const void* line, float* result);

void NFS_MATH_THISCALL tCubic1D_ClampSecondDerivative(void* self, float limit);

void FillSixteenTapOffsets(unsigned width, unsigned height, void* out);

void NFS_MATH_THISCALL UnpackSignedAndUnsignedQuads(const void* self,
                                               float* result);

void TurnRowsAboutFirstAxis(const void* source, float turns, void* result);

void TurnRowsAboutSecondAxis(const void* source, float turns, void* result);

void TurnRowsAboutThirdAxis(const void* source, float turns, void* result);

Calculation SineByPolynomial(float angle);

Calculation CosineOfAngle(float angle);

void SineAndCosineFromWord(void* sine, void* cosine, unsigned short turn);

Calculation NFS_MATH_STDCALL TrapezoidWindow(float value, float centre,
                                        float width, float);

void MultiplyMatrices(void* result, const void* first, const void* second);

void MultiplyMatricesForward(const void* first, const void* second,
                             void* result);

void NFS_MATH_THISCALL UnpackNormalAndTangent(const unsigned short* self,
                                         float* result);

void NFS_MATH_THISCALL UnpackByteIntoSlot(const unsigned char* self, unsigned index,
                                     float* result);

void UnpackColour(unsigned packed, float* result);

void UnpackColourWithOffsets(unsigned packed, const void* shift,
                             const void* scale, const void* secondShift,
                             void* result);

void MakeTurnMatrixFromThree(const float* turns, void* matrix);

void MakeTurnAboutFirstAxis(float* matrix, float turns);

void MakeTurnAboutSecondAxis(float* matrix, float turns);

void MakeTurnAboutThirdAxis(float* matrix, float turns);

void SpinRowsAboutFirstAxis(const float* source, float turns,
                            float* destination);

void SpinRowsAboutSecondAxis(const float* source, float turns,
                             float* destination);

void SpinRowsAboutThirdAxis(const float* source, float turns,
                            float* destination);

bool NFS_MATH_REGPARM3 PointInsideRing(const void* point, int, int count,
                                  const void* ring);

bool PointInsideRingOnStack(const void* point, const void* ring, int count);

bool PointInsideWideRing(const void* point, const void* ring, int count);

bool TurnedBoxesOverlap(const void* first, const void* second, void* answer);

float NFS_MATH_THISCALL LargestEdgeCrossXY(const void* self, const void* point);

void BlendTurns(const void* first, const void* second, void* result,
                float amount);

void NFS_MATH_THISCALL AxisAngleToRows(void* result, float angle, float axisLead,
                                 float axisAcross, float axisThrough);

void NFS_MATH_THISCALL AxisAngleToAffine(void* result, float angle, float axisLead,
                                    float axisAcross, float axisThrough);

void NFS_MATH_THISCALL TransformVectorArray(const void* self, int count,
                                       const void* source, int sourceStride,
                                       void* destination,
                                       int destinationStride);

float* ClampVectorBetween(float* value, const float* low, const float* high);

Calculation RootOfOnePlus(float value);

float NFS_MATH_STDCALL ShapeAxisIntoRange(int reading, int bend, int low,
                                     int high);

void NFS_MATH_THISCALL UnpackTwelveBitQuad(const void* self, float* result);

void NFS_MATH_THISCALL UnpackSixBitQuad(const void* self, const float* table,
                                   float* result);

void UnpackBytesToVector(unsigned packed, const void* offset,
                         const void* scale, const void* bias, void* result);

void NFS_MATH_THISCALL UnpackBytesThroughBlock(const void* self, const void* block,
                                          float* result);

void NFS_MATH_THISCALL ExpandPackedFrameRows(const void* self, void* result);

void ClosestPointOnSegmentXZBody(const float* point, const void* segment, float* result);
void ClosestPointOnSegmentXZ(const float* point, const void* segment, float* result);

} // namespace nfs::math
