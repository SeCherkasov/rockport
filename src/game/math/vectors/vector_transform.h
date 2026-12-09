#pragma once

namespace nfs::math {

void AxisAngleToAffine_6bd980(void* result, const void* axis, unsigned angle);
void* MultiplyByTranslation_6bdd50(void* result, const void* source, const void* place);
void* eCreateRotationZ(float* result, unsigned angle);
void* eRotateX(void* result, const void* source, unsigned angle);
void* eRotateY(void* result, const void* source, unsigned angle);
void* eRotateZ(void* result, const void* source, unsigned angle);
void* eInvertRotationMatrix(void* result, const void* source);

void* eMulVector(void* result, const void* matrix, const void* vector);
// Reads XYZ with an implicit W of 1 and writes all four components.
void* eMulVector3(void* result, const void* matrix, const void* vector);

// Assembly callers can observe the original volatile register results.
void TransformVector3PhysicalReply(void* result, const void* matrix, const void* vector);

}  // namespace nfs::math
