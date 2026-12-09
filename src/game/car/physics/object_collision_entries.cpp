#include "game/car/physics/object_collision.h"
#include "core/hook.h"

namespace nfs::car {
void OnObjectOverlap_6998c0(void* first, void* second) {
    ObjectCollisionPass::RunArguments(first, second);
}
unsigned char ResolveObjectCollision_698650(void* first, void* second,
    void* firstPrimitive, void* secondPrimitive, const unsigned* normal,
    const unsigned* point, unsigned depth, unsigned edge) {
    return ObjectCollisionResponse::ResolveArguments(first, second, firstPrimitive,
        secondPrimitive, normal, point, depth, edge);
}
}
NFS_BIND_CODE(0x006998c0, nfs::car::OnObjectOverlap_6998c0);
NFS_DIAGNOSTIC_CODE(0x006998c0, nfs::car::OnObjectOverlap_6998c0);
NFS_BIND_CODE(0x00698650, nfs::car::ResolveObjectCollision_698650);
NFS_DIAGNOSTIC_CODE(0x00698650, nfs::car::ResolveObjectCollision_698650);
