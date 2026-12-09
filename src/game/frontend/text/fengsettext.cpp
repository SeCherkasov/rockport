#include "game/frontend/text/fewidestring.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"




// The unformatted twin of DoPrintf_515d20 (frontend/frontend00515d20.cpp):
// the text arrives ready and is handed to the object's string field.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


// 0x00515CF0, 43 bytes. The object comes in esi (`test esi,esi` first),
// the text in ecx, and one stack word that is the answer. A null object
// answers 0. When the field's length +0x68 is below 0x400 (unsigned
// `jae`) the byte at text[length - 1] -- in the caller's own text -- is
// cleared (0x00515CFE); the text goes to the field at +0x64 (0x0057E8C0)
// and bit 0x400002 into +0x1C. cdecl, bare `ret`. No caller in the image.
int SetTextBody_515cf0(char* text, void* object, int answer) {
    if (object == nullptr) {
        return 0;
    }
    const unsigned length = At<unsigned>(object, 0x68);
    if (length != 0 && length < 0x400u) {
        text[length - 1u] = 0;
    }
    reinterpret_cast<::nfs::frontend::FEWideString*>(
        static_cast<unsigned char*>(object) + 0x64)->AssignNarrow(text);
    At<unsigned>(object, 0x1c) |= 0x400002u;
    return answer;
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
NFS_TAKE_ECX_ESI_CDECL_R(1, int, SetText_515cf0,
                         ([[maybe_unused]] char* text,
                          [[maybe_unused]] void* object,
                          [[maybe_unused]] int answer),
                         SetTextBody_515cf0)

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515cf0, nfs::frontend::SetText_515cf0);
NFS_DIAGNOSTIC_CODE(0x00515cf0, nfs::frontend::SetText_515cf0);
