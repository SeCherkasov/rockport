#include "game/frontend/resources/geometry_slot_pools.h"
#include "core/hook.h"

// All three operations are ordinary cdecl, zero stack words, full EAX reply.
// 56FD30 is the native duplicate of the same primary teardown sequence.
NFS_BIND_CODE(0x0056f920, nfs::frontend::GeometrySlotPools::CreatePrimary);
NFS_DIAGNOSTIC_CODE(0x0056f920, nfs::frontend::GeometrySlotPools::CreatePrimary);
NFS_BIND_CODE(0x0056f960, nfs::frontend::GeometrySlotPools::DestroyPrimary);
NFS_DIAGNOSTIC_CODE(0x0056f960, nfs::frontend::GeometrySlotPools::DestroyPrimary);
NFS_BIND_CODE(0x0056fd30, nfs::frontend::GeometrySlotPools::DestroyPrimary);
NFS_DIAGNOSTIC_CODE(0x0056fd30, nfs::frontend::GeometrySlotPools::DestroyPrimary);
NFS_BIND_CODE(0x0056f9c0, nfs::frontend::GeometrySlotPools::AllocatePolygon);
NFS_DIAGNOSTIC_CODE(0x0056f9c0, nfs::frontend::GeometrySlotPools::AllocatePolygon);
