#pragma once

#include "game/math/calculation.h"

namespace nfs::math {

int FloorToInt(float value);
int CeilingToInt(float value);
float AbsoluteValue(float value);
float LargerThrough(const float* left, const float* right);
float SmallerThrough(const float* left, const float* right);
float ExpandByte(const float* table, unsigned char value);
float ExpandShort(const float* table, unsigned short value);
float LerpTowards(float from, float to, float amount);
void LerpThroughPointers(float* result, float amount, const float* from, const float* to);
void LerpWithBias(float from, float to, float amount, const float* bias, float* result);
float CubicHorner(float t, float constant, float linear, float quadratic, float cubic);
unsigned Length2Bits(float x, float y);
unsigned Length3Bits(float x, float y, float z);
float ClampToMargins(float centre, float value, float above, float below);
float ClampToMargin(float centre, float value, float margin);
float LargerThenCapped(float left, float right, float cap);
bool WithinMargin(float centre, float value, float margin);
void ClearIfBetween(float* value, float low, float high);
int LargerInt(int left, int right);
int SmallerInt(int left, int right);
int WithinMarginOfDifference(float left, float right, float margin);

Calculation CosineDirect(float angle);
Calculation SineDirect(float angle);
Calculation SineOfTurns(float turns);
Calculation CosineOfTurns(float turns);
Calculation SineOfScaledRadians(float angle);
Calculation CosineOfScaledRadians(float angle);
Calculation LoadThrough(const float* value);
Calculation Interpolate(float low, float high, float amount);
void MakeIdentityQuaternion(float* quaternion);
void AccumulateInto3(float* left, const float* right);
void ScaleInPlace4(float* values, float amount);
Calculation AngleTurns_5ce850(const float* first, const float* second);
Calculation Sine_8243c5(float value);
Calculation Sine_5b0f80(float radians);
Calculation Multiply_648ef0(float left, float right);
Calculation Divide_648f00(float left, float right);
Calculation ScaledProduct_667740(float left, float right);
long long Cross_5c7250(const float* a, const float* b, const float* c);
int Reciprocal_45d900(int value);
unsigned short ArcCosine_4623c0(unsigned bits);

#if defined(__x86_64__)
void MakeLineThroughPoints(float* coefficients, float x1, float y1, float x2, float y2);
int StrictlyWithinMargin(float value, float centre, float margin);
Calculation PathTurnAngle(float first, float second, const float* span);

// Native callers pass scalar operands and constants after reading their own
// object layout; these numerical bodies carry no historical field offsets.
float ProductWithConstants(float left, float right, float first, float second);
float CountTimesRate(int count, float rate);
bool WithinFixedMargin(float centre, float value, float margin);
float SignedByFlags(unsigned char flags, float value, unsigned positive, unsigned negative, float scale);
Calculation NegatedBiasedLerp(float amount, float from, float to, float bias, float scale);
Calculation ScaleAndKeepProduct(float source, float argument, float scale, float& kept);
float ScaledPosition(float value, float origin, float span, float scale);
float InverseOfLine(float value, float slope, float intercept, float threshold);
float BlendedRatio(float value, float argument, bool hasArgument, float scale);
#endif

}  // namespace nfs::math
