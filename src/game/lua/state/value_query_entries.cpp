#include "game/lua/state/value_stack.h"

#include "core/hook.h"

namespace nfs::lua {
void* __attribute__((regparm(2))) ResolveTag(void* state, int index) {
    return static_cast<ValueStack*>(state)->PseudoIndex(index);
}
void* __attribute__((regparm(2))) Slot_6059a0(void* state, int index) {
    return static_cast<ValueStack*>(state)->Index(index);
}
void* __attribute__((regparm(2))) SlotChecked_6059c0(void* state, int index) {
    return static_cast<ValueStack*>(state)->Find(index);
}
void MoveEntries_6059e0(void* source, void* destination, int count) {
    static_cast<ValueStack*>(source)->MoveTo(static_cast<ValueStack*>(destination), count);
}
int Kind_605bd0(void* state, int index) {
    return static_cast<ValueStack*>(state)->Kind(index);
}
const char* KindName_605c00(void*, int kind) {
    return ValueStack::KindName(kind);
}
int Test_605c20(void* state, int index) {
    return static_cast<ValueStack*>(state)->IsNativeFunction(index);
}
template <int First, int Second>
int KindIsEither(void* state, int index) {
    static_assert((First == 4 && Second == 3) || (First == 7 && Second == 2));
    if constexpr (First == 4) return static_cast<ValueStack*>(state)->HasStringRepresentation(index);
    return static_cast<ValueStack*>(state)->IsUserData(index);
}
int Test_605ce0(void* state, int index) {
    return static_cast<ValueStack*>(state)->Boolean(index);
}
int IsNumber_60aeb0(void* state, int index) {
    return static_cast<ValueStack*>(state)->IsNumber(index);
}
float ValueAtIndex(void* state, int index) {
    return static_cast<ValueStack*>(state)->Number(index);
}
}

NFS_BIND_CODE(0x00605950, nfs::lua::ResolveTag);
NFS_DIAGNOSTIC_CODE(0x00605950, nfs::lua::ResolveTag);
NFS_BIND_CODE(0x006059a0, nfs::lua::Slot_6059a0);
NFS_DIAGNOSTIC_CODE(0x006059a0, nfs::lua::Slot_6059a0);
NFS_BIND_CODE(0x006059c0, nfs::lua::SlotChecked_6059c0);
NFS_DIAGNOSTIC_CODE(0x006059c0, nfs::lua::SlotChecked_6059c0);
NFS_BIND_CODE(0x006059e0, nfs::lua::MoveEntries_6059e0);
NFS_DIAGNOSTIC_CODE(0x006059e0, nfs::lua::MoveEntries_6059e0);
NFS_BIND_CODE(0x00605bd0, nfs::lua::Kind_605bd0);
NFS_DIAGNOSTIC_CODE(0x00605bd0, nfs::lua::Kind_605bd0);
NFS_BIND_CODE(0x00605c00, nfs::lua::KindName_605c00);
NFS_DIAGNOSTIC_CODE(0x00605c00, nfs::lua::KindName_605c00);
NFS_BIND_CODE(0x00605c20, nfs::lua::Test_605c20);
NFS_DIAGNOSTIC_CODE(0x00605c20, nfs::lua::Test_605c20);
NFS_BIND_CODE(0x00605c60, nfs::lua::KindIsEither<4, 3>);
NFS_DIAGNOSTIC_CODE(0x00605c60, nfs::lua::KindIsEither<4, 3>);
NFS_BIND_CODE(0x00605ca0, nfs::lua::KindIsEither<7, 2>);
NFS_DIAGNOSTIC_CODE(0x00605ca0, nfs::lua::KindIsEither<7, 2>);
NFS_BIND_CODE(0x00605ce0, nfs::lua::Test_605ce0);
NFS_DIAGNOSTIC_CODE(0x00605ce0, nfs::lua::Test_605ce0);
NFS_BIND_CODE(0x0060aeb0, nfs::lua::IsNumber_60aeb0);
NFS_DIAGNOSTIC_CODE(0x0060aeb0, nfs::lua::IsNumber_60aeb0);
NFS_BIND_CODE(0x0060b060, nfs::lua::ValueAtIndex);
NFS_DIAGNOSTIC_CODE(0x0060b060, nfs::lua::ValueAtIndex);
