#include "game/car/powertrain/drivetrain_shift_points.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"

// Two bodies, 0x006732E0 and 0x00678BC0, and they are the same twelve steps.
// Three attribute collections are bound to handles,
// the three are handed to the weighted average at 0x00673120, and the three
// are released again before the answer is read back.
//
// The three keys are literals in the body and the hash table names all three:
// 0xF1F5FBC7 "engine", 0xC92A0142 "induction", 0x07A7A3E5 "transmission".
// Each is looked up on the owner the caller hands in, and a lookup that
// answers nothing falls back on DefaultValuePtr(0xC) -- the shared block of
// zeros -- exactly as every other reader of the database does.
//
// The three binds are three different instantiations: 0x004AB2C0, 0x0066B970
// and 0x004AB5D0, ours as attrib::HandleBind over their own tags. Which tag
// goes with which key is not a guess, and it is not read off one body either:
// the two here bind the same three keys in different orders -- 0x006732E0
// takes engine, induction, transmission and 0x00678BC0 takes transmission,
// engine, induction -- and the pairing of key to bind address is the same in
// both. Engine is 0x004AB2C0, induction 0x0066B970, transmission 0x004AB5D0.
//
// The answer of 0x006732E0 is narrowed. The original puts what 0x00673120 leaves in st(0)
// down as four bytes at 0x006733AC, releases the three handles, and only then
// reads those four bytes back with `fld` at 0x006733E0. Both halves of that
// matter: the width, because 0x00673120 ends on arithmetic and hands back
// eighty bits; and the order, because the value is read after the releases and
// not before. The `volatile float` slot spells out both -- naming the type is
// not the rounding, as docs/WORKFLOW.md records.
//
// The SEH frame is not reproduced. Its state word walks 0, 1, 2 and back down
// as the three handles are built and released, which is the unwinder's account
// of how many of them are live; this module is built without unwinding.
//
// Subsystem: not proven, so the file stays in the debt. The body has no
// callers in the image at all, and every one of its callees is attribute
// plumbing that every consumer of the database reaches -- the same shape of
// evidence that once made a texture-name hash look like the string subsystem.
// The three keys say car physics and the callees say attrib; a witness that
// settles it is not here.

namespace nfs::attrib {

// attrib/bind.cpp. Declared here rather than reached by address: 0x004AB2C0
// and the other two are ours, and OriginalAt on them would come straight back.
// The convention is spelled here as well as at the definition -- `make decls`
// reads both heads, and one without the macro links silently and calls cdecl.
struct Bind_4ab2c0;
struct Bind_4ab5d0;
struct Bind_66b970;
template <class T>
CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle* self, void* source,
                                          unsigned unknown_0c,
                                          void* unknown_00);

// attrib/weightedsamples.cpp, 0x00673120. The answer is `long double` because
// that is what is in st(0) when it returns.
long double AverageWeightedSamples_673120(void* source, void* subject,
                                          void* context, unsigned char gate,
                                          void* extra);

}  // namespace nfs::attrib

namespace nfs::attrib {
namespace {

// The record size handed to DefaultValuePtr at all three sites. It ignores the
// number and answers the shared block of zeros; it is carried because the
// original carries it.
constexpr unsigned kRecordSize = 0xcu;

// One key looked up on the owner, with the fallback the original writes out at
// each of the three sites.
void* ValueOrDefault(void* owner, unsigned key) {
    void* const found = ::nfs::attrib::GetValuePtr(owner, key, 0);
    if (found != nullptr) {
        return found;
    }
    return ::nfs::attrib::DefaultValuePtr(kRecordSize);
}

}  // namespace

float AverageWeightedOverParts_6732e0(void* owner, unsigned char gate,
                                      void* extra) {
    ::nfs::attrib::CollectionHandle engine;
    ::nfs::attrib::HandleBind<::nfs::attrib::Bind_4ab2c0>(
        &engine, ValueOrDefault(owner, 0xf1f5fbc7u), 0u, nullptr);

    ::nfs::attrib::CollectionHandle induction;
    ::nfs::attrib::HandleBind<::nfs::attrib::Bind_66b970>(
        &induction, ValueOrDefault(owner, 0xc92a0142u), 0u, nullptr);

    ::nfs::attrib::CollectionHandle transmission;
    ::nfs::attrib::HandleBind<::nfs::attrib::Bind_4ab5d0>(
        &transmission, ValueOrDefault(owner, 0x07a7a3e5u), 0u, nullptr);

    volatile float slot = static_cast<float>(
        ::nfs::attrib::AverageWeightedSamples_673120(&engine, &induction,
                                                     &transmission, gate,
                                                     extra));

    ::nfs::attrib::HandleRelease(&transmission);
    ::nfs::attrib::HandleRelease(&induction);
    ::nfs::attrib::HandleRelease(&engine);

    return slot;
}

// 0x00678BC0, 278 bytes. The same three collections bound to the same three
// handles, handed to the search at 0x00673400 rather than to the average, and
// the answer is a byte rather than a float -- `mov bl,al` at 0x00678C99 keeps
// it across the three releases and `mov al,bl` at 0x00678CC8 puts it back.
//
// Two things about it are not the shape and are read off the bytes. The order
// the three are bound in is transmission, engine, induction, which is not the
// order 0x006732E0 uses; and the order they are handed to 0x00673400 in is
// that same order again, so the search's `owner` is the transmission handle
// and its `track` is the engine one.
bool BindPartsAndResolveSegments_678bc0(void* owner, float* primary,
                                        float* secondary, unsigned count) {
    ::nfs::attrib::CollectionHandle transmission;
    ::nfs::attrib::HandleBind<::nfs::attrib::Bind_4ab5d0>(
        &transmission, ValueOrDefault(owner, 0x07a7a3e5u), 0u, nullptr);

    ::nfs::attrib::CollectionHandle engine;
    ::nfs::attrib::HandleBind<::nfs::attrib::Bind_4ab2c0>(
        &engine, ValueOrDefault(owner, 0xf1f5fbc7u), 0u, nullptr);

    ::nfs::attrib::CollectionHandle induction;
    ::nfs::attrib::HandleBind<::nfs::attrib::Bind_66b970>(
        &induction, ValueOrDefault(owner, 0xc92a0142u), 0u, nullptr);

    const bool answer = (::nfs::car::DrivetrainShiftPoints::Compute(
        &transmission, &engine, &induction, primary, secondary, count) & 0xffu) != 0;

    ::nfs::attrib::HandleRelease(&induction);
    ::nfs::attrib::HandleRelease(&engine);
    ::nfs::attrib::HandleRelease(&transmission);

    return answer;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006732e0, nfs::attrib::AverageWeightedOverParts_6732e0);
NFS_DIAGNOSTIC_CODE(0x006732e0, nfs::attrib::AverageWeightedOverParts_6732e0);
NFS_BIND_CODE(0x00678bc0, nfs::attrib::BindPartsAndResolveSegments_678bc0);
NFS_DIAGNOSTIC_CODE(0x00678bc0, nfs::attrib::BindPartsAndResolveSegments_678bc0);
