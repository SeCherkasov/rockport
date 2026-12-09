#pragma once

#include "game/math/calculation.h"

// Numerical kernels shared by the original i686 entries and native x64.
// Float stores are explicit; Calculation is used only between those stores.
namespace nfs::math::geometry {
bool SegmentSphere(const float* from, const float* to,
                           const float* centre, float radius, float* result);

bool IntersectCircle(float first_x, float first_y, float second_x,
                               float second_y, float center_x, float center_y,
                               float radius, float* first, float* second);

void* FitSphereAndBox(void* sphere, unsigned count,
                             const unsigned char* points, unsigned unused,
                             float* lowest, float* highest);

int IntersectThreePlanes(const float* third, const float* first,
                             const float* second, float* out);

bool CrossSegmentWithPlane(const float* point, const float* end,
                               const float* normal, float* out,
                               const float* start);

void Project(const float* query, const float* origin, float scale,
                    const float* delta, float* nearest);

void SphereSurfaceRay(float* answer, const float* centre,
                                 float radius, const float* origin,
                                 const float* heading);

bool SphereAgainstOrientedBox(void* sphere, void* box, void* contact);

bool CollideSphereBox(void* sphere, const void* box, void* contact);

bool CollideBoxBox(void* first, void* second, void* contact);

unsigned char TouchSpheres(const void* first, const void* second,
                                  void* out);

bool SegmentAgainstOrientedBox(const float* start, const float* direction,
                                      const float* centre, const void* matrix,
                                      const float* extents, float* hit);
// Rows in these views are four floats apart; ownership stays with the caller.
struct BoxView { const float* centre; const float* axes; const float* scaledAxes; const float* halfExtents; };
bool BoxFaceAxesOverlap(BoxView first, BoxView second);
float NearestEdgeDistance(const float* point, const unsigned char* vertices,
                          const signed char* count, unsigned stride, float limit);
Calculation DistanceToLine2D(const float* point,const float* base,const float* other);
float ResolveDiagonalContact(const float* ends,const float* hit,float* normal,float* chosen);
void AccumulateContactOffset(float* offset,const float* normal,float depth);
void BuildBoxCorners(const float* centre,const float* extents,const void* matrix,
                     const float* signs,float* corners);
void OffsetDiagonal(const float* near,const float* far,const float* offset,float* ends);
void SegmentDifferenceAndInverse(const float* start,const float* end,float* difference,float* inverse);
bool PointWithinRadiusStrict(const float* centre,const float* point,float radius);
float OutlineDistance(const float* low,const float* high,const signed char* count,
                      const unsigned char* vertices,const float* point,bool outside,float limit);
bool BuildQuadPlanes(float* quad,float* planes,float* distances,float epsilon);
float SegmentReach(const float* from,const float* to,float scale);
void ScaleAddThree(const float* direction,float scale,const float* origin,float* result);
int SegmentWithinRadius(const float* origin,const float* direction,const float* query,
                        float radius,float* nearest);
Calculation SphereExit(const float* centre, const float* point,
                       const float* direction, float radius);
Calculation SquaredDistance(const float* left, const float* right);
float LengthFour(const float* value);
float Distance2D(const float* left, const float* right);
Calculation Distance3DRaw(const float* left, const float* right, bool xFirst);
float Distance3D(const float* left, const float* right, bool xFirst);
Calculation HeightAtPoint(const float* planePoint, const float* normal,
                          const float* query);
}
