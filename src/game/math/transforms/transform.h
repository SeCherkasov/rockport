#pragma once

#include <cstddef>

namespace nfs::math {

struct MatrixAffineEntries;

void Transpose4x4_4665b0(const void* source, void* destination);
void ComposeQuaternions(const float* first, const float* second, float* result);
void QuaternionToAffine(const void* quaternion, void* result);
void MultiplyMatricesBuffered(const void* left, const void* right, void* result);

void TransformVector_401670(const void* vector, const void* matrix, void* result);
void TransformPoint(const float* point, const void* matrix, float* result);
void RotateDirection_5c8c90(const void* matrix, const void* vector, void* result);

void TransformFourVector(const float* vector, const void* matrix, float* result);

void CopyMatrix4x4_444fe0(void* destination, const void* source);

struct Matrix4;

// Binary quaternion storage, in the game's x/y/z/w component order.
struct __attribute__((may_alias)) Quaternion {
    float x, y, z, w;

    // The output may alias either input. All four products precede publication.
    void Compose(const Quaternion& second, Quaternion& result) const;
    void WriteAffine(Matrix4& result) const;

private:
    static void ComposeArguments(const float* const& first,
                                 const float* const& second,
                                 float* const& result);
    static void WriteAffineArguments(const void*& quaternion,
                                     void* const& result);
    friend void ComposeQuaternions(const float*, const float*, float*);
    friend void QuaternionToAffine(const void*, void*);
};

// Four contiguous rows; no alignment or padding beyond the original floats.
struct __attribute__((may_alias)) Matrix4 {
    float rows[4][4];

    // Construct side/up/forward rows before the ordered output copy.
    static void* BuildDirectionFrame(void* out, const void* forward, const void* up);

    // Three raw input words are captured before the ordered x/y/z outputs.
    void Rotate(const float* vector, float* result) const;
    void TransformPoint(const float* point, float* result) const;
    // Homogeneous multiplication uses all four input and output components.
    void TransformFour(const float* vector, float* result) const;
    // Packed XYZ -> XYZW and XYZW -> XYZ streams have different native
    // addition orders. Outputs are published individually, including overlap.
    void TransformPoints3To4(unsigned count, const float* source, float* result) const;
    void TransformPoints4To3(unsigned count, const float* source, float* result) const;
    // Accumulate the three affine columns, leaving every fourth word alone.
    void AccumulateAffine(float scale, const Matrix4& other);
    // The scene basis conversion permits exact and partial overlap.
    unsigned ChangeSceneBasis(Matrix4& result) const;
    // A direction has a fourth output component of zero.
    void RotateDirection(const float* vector, float* result) const;

    // Copy in native row order, without staging the entire matrix.
    void CopyTo(Matrix4& result) const;

    // Exact self-aliasing is staged; other overlap keeps the forward copy order.
    void TransposeTo(Matrix4& result) const;
    // Every element is rounded into a temporary matrix before any output copy.
    void Multiply(const Matrix4& right, Matrix4& result) const;

private:
    friend struct MatrixAffineEntries;
    static void BuildDirectionAxes(float* rows, const void* forward, const void* up);
    static void AccumulateAffineArguments(Matrix4* self,
                                          const volatile unsigned* words);
    static unsigned ChangeSceneBasisArguments(volatile unsigned* words);
    static void RotateArguments(const void* const& vector,
                                const void* const& matrix,
                                void* const& result);
    static void TransformPointArguments(const float* const& point,
                                        const void* const& matrix,
                                        float* const& result);
    static void TransformFourArguments(const float* const& vector,
                                       const void* const& matrix,
                                       float* const& result);
    friend void TransformFourVector(const float*, const void*, float*);
    friend void TransformVector_401670(const void*, const void*, void*);
    friend void TransformPoint(const float*, const void*, float*);

    static void CopyArguments(void* const& destination, const void*& source);
    friend void CopyMatrix4x4_444fe0(void*, const void*);

    static void MultiplyArguments(const void* const& left,
                                  const void* const& right,
                                  void* const& result);
    friend void MultiplyMatricesBuffered(const void*, const void*, void*);
};

static_assert(sizeof(Quaternion) == 0x10);
static_assert(alignof(Quaternion) == 4);
static_assert(offsetof(Quaternion, w) == 0x0c);
static_assert(sizeof(Matrix4) == 0x40);
static_assert(alignof(Matrix4) == 4);
static_assert(offsetof(Matrix4, rows) == 0);

}  // namespace nfs::math
