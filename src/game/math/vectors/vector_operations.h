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
float* MakeScaleMatrix(float* result, float x, unsigned y, unsigned z);
void* NFS_THISCALL InitStepRange(void* self, unsigned tag, int count,
                                 float first, float last);
float ConstantZero();
void Lerp3AmountFirst(float amount, const float* from, const float* to,
                      float* result);
void Lerp3AmountThird(const float* from, const float* to, float amount,
                      float* result);
void Lerp3ResultFirst(float* result, float amount, const float* from,
                      const float* to);
float* QuaternionAxisZ(const float* quaternion, float* result);
bool WithinEpsilon3(const float* a, const float* b);
float* QuaternionAxisY(const float* quaternion, float* result);
float* QuaternionToMatrix3(const float* quaternion, float* result);
void NFS_THISCALL LerpSelectedFields(void* result, float amount,
                                     const void* from, const void* to);
void MultiplyMatrix4(const float* a, const float* b, float* out);
void MultiplyMatrix3In4(const float* a, const float* b, float* out);
void BuildRotate(float* result, float degrees, float x, float y,
                       float z);
void Add3(const float* a, const float* b, float* result);
float* QuaternionAxisX(const float* quaternion, float* result);
void Lerp4(const float* from, const float* to, float amount, float* result);
void MultiplyAdd4(const float* a, float amount, const float* b,
                  float* result);
void AddScaled4(const float* a, const float* b, float amount, float* result);
float TripleProduct(float ax, float ay, float az, float bx, float by, float bz,
                    float cx, float cy, float cz);
void AddInto3(float* result, const float* a, const float* b);
void Add4(const float* a, const float* b, float* result);
void Subtract3(const float* a, const float* b, float* result);
void Subtract4(const float* a, const float* b, float* result);
void MultiplyInto3(float* result, const float* a, const float* b);
void Scale3(const float* v, float amount, float* result);
void UMath_ScaleAdd(const float* a, float amount, const float* b,
                  float* result);
void AddScaled3(const float* a, const float* b, float amount, float* result);
void Negate3Keep4(const float* v, float* result);
void Negate3(float* v);
void NFS_STDCALL BlendOne(float* result, const float* to, const float* from,
                          float amount);
float Dot2(const float* a, const float* b);
void NFS_FASTCALL MatrixToQuaternionFast(const float* matrix, float* result);
template <unsigned Row, bool Transposed>
void MatrixToQuaternion(const float* matrix, float* result);
template <unsigned Axis>
float NFS_THISCALL LerpThroughPointer(const void*, float);
template <unsigned Axis>
float CrossAbout(const float*, const float*, const float*);
template <unsigned Axis>
float CrossAboutSecondFirst(const float*, const float*, const float*);
template <unsigned Axis>
float DistanceSquared2(const float*, const float*);
template <unsigned Axis>
Calculation Length2(const float*);
template <unsigned Axis>
float Cross2(const float*, const float*);
float ScaleWordRadians(unsigned short value);
float ScaleWordDegrees(unsigned short value);
} // namespace nfs::math
