#include "platform/render.h"

#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdio>

using Matrix = std::array<float, 16>;
using namespace nfs::platform::render;

static unsigned Word(float value) { return std::bit_cast<unsigned>(value); }
static void Near(float actual, float expected) { assert(std::abs(actual - expected) < 0.0001f); }

int main() {
    Matrix transform{};
    MatrixTranslation(transform.data(), Word(4), Word(5), Word(6));
    transform[0] = 2; transform[5] = 3; transform[10] = 4;
    float vector[4]{1, 2, 3, 99};
    Vec3Transform(vector, vector, transform.data());
    Near(vector[0], 6); Near(vector[1], 11); Near(vector[2], 18); Near(vector[3], 1);
    float normal[3]{1, 2, 3};
    Vec3TransformNormal(normal, normal, transform.data());
    Near(normal[0], 2); Near(normal[1], 6); Near(normal[2], 12);
    float four[4]{1, 2, 3, 2};
    Vec4Transform(four, four, transform.data());
    Near(four[0], 10); Near(four[1], 16); Near(four[2], 24); Near(four[3], 2);

    Matrix inverse = transform;
    float determinant = 0;
    assert(MatrixInverse(inverse.data(), &determinant, inverse.data()) == inverse.data());
    Near(determinant, 24);
    Matrix product = transform;
    MatrixMultiply(product.data(), product.data(), inverse.data());
    for (unsigned i = 0; i < 16; ++i) Near(product[i], i % 5 == 0 ? 1 : 0);
    product = transform;
    MatrixMultiply(inverse.data(), product.data(), inverse.data());
    for (unsigned i = 0; i < 16; ++i) Near(inverse[i], i % 5 == 0 ? 1 : 0);
    Matrix transposed = transform;
    MatrixTranspose(transposed.data(), transposed.data());
    Near(transposed[3], 4); Near(transposed[7], 5); Near(transposed[11], 6);
    Matrix singular{}, untouched;
    untouched.fill(123);
    assert(MatrixInverse(untouched.data(), &determinant, singular.data()) == nullptr);
    Near(determinant, 0);
    for (float x : untouched) Near(x, 123);
    assert(MatrixInverse(untouched.data(), nullptr, singular.data()) == nullptr);

    struct Point { float x, y, z, guard; } points[]{{1, 2, 3, 71}, {2, 3, 4, 72}};
    Vec3TransformCoordArray(points, sizeof(Point), points, sizeof(Point), transform.data(), 2);
    Near(points[0].x, 6); Near(points[1].z, 22);
    Near(points[0].guard, 71); Near(points[1].guard, 72);
    float unit[3]{3, 4, 0};
    Vec3Normalize(unit, unit);
    Near(unit[0], 0.6f); Near(unit[1], 0.8f);
    float zero[3]{};
    Vec3Normalize(zero, zero);
    for (float x : zero) Near(x, 0);

    Matrix projection;
    MatrixOrthoLH(projection.data(), Word(10), Word(20), Word(2), Word(12));
    Near(projection[0], .2f); Near(projection[5], .1f);
    Near(projection[10], .1f); Near(projection[14], -.2f); Near(projection[15], 1);
    MatrixPerspectiveLH(projection.data(), Word(4), Word(8), Word(2), Word(12));
    Near(projection[0], 1); Near(projection[5], .5f);
    Near(projection[10], 1.2f); Near(projection[14], -2.4f);
    Near(projection[11], 1); Near(projection[15], 0);
    Point projected{1, 2, 4, 73};
    Vec3TransformCoordArray(&projected, sizeof(Point), &projected, sizeof(Point), projection.data(), 1);
    Near(projected.x, .25f); Near(projected.y, .25f); Near(projected.z, .6f);
    Near(projected.guard, 73);
    std::puts("Render math: inverse/singular/alias/stride/projection PASS");
}
