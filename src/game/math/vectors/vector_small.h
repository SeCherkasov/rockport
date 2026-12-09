#pragma once
#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original.h"
#else
#ifndef NFS_THISCALL
#define NFS_THISCALL
#define NFS_STDCALL
#define NFS_FASTCALL
#endif
#endif

namespace nfs::math {
float* Copy3WithWord(float* result, const float* source, unsigned fourth);
float* Copy3(float* result, const float* source);
float* NFS_THISCALL Copy3Into(float* self, const float* source);
float* Add2(float* result, const float* left, const float* right);
float* Subtract2(float* result, const float* left, const float* right);
float* NFS_THISCALL Subtract2From(const float* self, float* result,
                                  const float* right);
Calculation NFS_THISCALL Length2Own(void* self);
float* Negate3Into(float* result, const float* source);
float* NFS_THISCALL Negate3IntoFromSelf(const float* self, float* result);
float* SwizzleZNegXY(float* result, const float* source);
float* SwizzleNegYZX(float* result, const float* source);
float* Scale3InPlace(float* target, float amount);
float* NFS_THISCALL Scale3InPlaceOwn(float* self, float amount);
float* NFS_THISCALL Scale2InPlaceOwn(float* self, float amount);
void Scale2Into(const float* source, float amount, float* result);
void Scale2InPlaceByValue(float* target, float amount);
float* NFS_THISCALL Divide2InPlaceOwn(float* self, float amount);
float* Subtract3InPlace(float* target, const float* value);
float* NFS_THISCALL Subtract3InPlaceOwn(float* self, const float* value);
float* NFS_THISCALL Subtract2InPlaceOwn(float* self, const float* value);
void NFS_THISCALL Add3InPlaceOwn(float* self, const float* value);
float* NFS_THISCALL Add2InPlaceOwn(float* self, const float* value);
float* NFS_THISCALL Add2ScalarsInPlaceOwn(float* self, float x, float y);
float NFS_THISCALL Dot2Own(const float* self, const float* value);
float Dot3PlusFourth(const float* plane, const float* point);
float DistanceSquaredAcross(const float* a, const float* b);
float DistanceSquared2Scalars(float x1, float y1, float x2, float y2);
float* Copy2Twice(float* first, float* second, const float* source);
float* NFS_THISCALL ReadTripleWithOne(void* self, float* result);
float* NFS_THISCALL SpreadIndirectField(void* self, float* result);
float* Add4Into(float* result, const float* left, const float* right);
float* NFS_THISCALL Add4IntoFromSelf(const float* self, float* result,
                                     const float* right);
float* NFS_THISCALL Subtract4IntoFromSelf(const float* self, float* result,
                                          const float* right);
void NFS_THISCALL Add4InPlaceOwn(float* self, const float* value);
float* NFS_THISCALL Scale4InPlaceOwn(float* self, float amount);
void Scale4Into(const float* source, float amount, float* result);
float* Scale4IntoFirst(float* result, const float* source, float amount);
float* NFS_THISCALL Scale4IntoFromSelf(const float* self, float* result,
                                       float amount);
float* Multiply4Into(const float* left, const float* right, float* result);
float* NFS_THISCALL Copy4Into(float* self, const float* source);
float LengthSquared4(const float* value);
float Dot3OverFourth(const float* left, const float* right);
float* Add3IntoFirst(float* result, const float* left, const float* right);
float* Subtract3IntoFirst(float* result, const float* left,
                          const float* right);
float* Multiply3IntoFirst(float* result, const float* left,
                          const float* right);
float* bScale(float* result, const float* source, float amount);
float* Scale3Into(const float* source, float amount, float* result);
float* NFS_THISCALL Add3IntoFirstFromSelf(const float* self, float* result,
                                          const float* left);
float* NFS_THISCALL Scale3IntoFirstFromSelf(const float* self, float* result,
                                            float amount);
float* NFS_THISCALL Scale3IntoFromSelf(const float* self, float* result,
                                       float amount);
float* NFS_THISCALL Scale2IntoFromSelf(const float* self, float* result,
                                       float amount);
float* Scale2IntoFirst(float* result, const float* source, float amount);
float* NFS_THISCALL Divide3InPlaceOwn(float* self, float amount);
float* SwizzleNegYZXKeep4(float* result, const float* source);
float* SwizzleZNegXYKeep4(float* result, const float* source);
float* Negate3Keep4Into(float* result, const float* source);
float* Copy3Twice(float* first, float* second, const float* source);
float DistanceSquared3(const float* a, const float* b);
float NFS_THISCALL DistanceSquared3FromSelf(const float* self,
                                            const float* other);
Calculation Distance2(const float* a, const float* b);
float* NFS_THISCALL MakeSquareAround(float* self, const float* centre,
                                     float radius);
Calculation NFS_THISCALL Normalize2Own(float* self);
void MultiplyAdd2IntoLast(const float* direction, float amount,
                          const float* base, float* result);
void Lerp2WithBias(const float* from, const float* to, float amount,
                   const float* bias, float* result);
void Blend2(const float* first, const float* second, float amount,
            float* result);
void SortTwoPairs(float* values);
float* ScreenProjectionPoint();
void WriteScreenProjectionPoint(const float* source);
Calculation NFS_THISCALL Length3At50Scaled(void* self);
template <unsigned Offset>
Calculation NFS_THISCALL Length3AtOffset(void* self);
template <unsigned Base>
void NFS_THISCALL StoreNegatedAt(void* self, unsigned index, float value);
template <unsigned Base>
void NFS_THISCALL StorePairNegatedSecond(void* self, unsigned index,
                                        float first, float second);
template <unsigned Low, unsigned High>
float* NFS_THISCALL MidpointOfPair(void* self, float* result);
template <unsigned Rate, unsigned First, unsigned Second, unsigned Third>
void NFS_THISCALL AdvanceThreeFields(void* self, float amount);
template <unsigned First, unsigned Second>
void NFS_THISCALL SplitTwoTriples(void* self, float* left, float* right);
template <unsigned Pointer, unsigned Stride>
void NFS_THISCALL StoreTripleInRecords(void* self, unsigned index,
                                       const float* value);
template <unsigned Pointer, unsigned Offset>
float NFS_THISCALL DotIndirectTriples(void* self);
template <unsigned Offset>
bool NFS_THISCALL DotAtLeastZero(void* self, const float* other);
} // namespace nfs::math
