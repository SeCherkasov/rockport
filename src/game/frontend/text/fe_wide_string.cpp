#include "game/memory/runtime_memory.h"
#include "game/frontend/text/fewidestring.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
void WideCopy_5b37c0(unsigned short* destination, const unsigned short* source);

namespace {

unsigned Length(const unsigned short* text) {
    unsigned length = 0;
    if (text != nullptr) {
        auto* const units = static_cast<const volatile unsigned short*>(text);
        while (units[length] != 0) {
            ++length;
        }
    }
    return length;
}
}  // namespace

void FEWideString::Initialize() {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    fields->buffer = nullptr;
    fields->field_4 = 0;
}

void FEWideString::Destroy() {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    unsigned short* const block = fields->buffer;
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
}

void FEWideString::SetLength(unsigned units) {
    SetLengthBorrowed(&units);
}

void FEWideString::SetLengthBorrowed(const volatile unsigned* incomingUnits) {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    const unsigned short* const held = fields->buffer;
    const unsigned length = Length(held);
    const unsigned units = *incomingUnits;
    if (units <= length) {
        return;
    }
    fields->field_4 = units;
    auto* const grown = static_cast<unsigned short*>(
        memory::runtime::Allocate(units * 2u + 2u));
    const unsigned short* const source = fields->buffer;
    WideCopy_5b37c0(grown, source);
    unsigned short* const previous = fields->buffer;
    ::nfs::memory::runtime::Release(previous);
    fields->buffer = grown;
}

void FEWideString::InitializeWide(const unsigned short* source) {
    Initialize();
    auto* const fields = static_cast<volatile FEWideString*>(this);
    if (source != nullptr) {
        const unsigned units = Length(source) + 1u;
        if (units != 0) {
            SetLength(units);
        }
        unsigned short* const destination = fields->buffer;
        WideCopy_5b37c0(destination, source);
    }
    const unsigned short* const held = fields->buffer;
    fields->field_4 = Length(held);
}

void FEWideString::CopyInitialize(const FEWideString* source) {
    Initialize();
    auto* const fields = static_cast<volatile FEWideString*>(this);
    auto* const incoming = static_cast<const volatile FEWideString*>(source);
    const unsigned short* const text = incoming->buffer;
    if (text != nullptr) {
        const unsigned units = Length(text) + 1u;
        if (units != 0) {
            SetLength(units);
        }
        const unsigned short* const sourceBuffer = incoming->buffer;
        unsigned short* const destination = fields->buffer;
        WideCopy_5b37c0(destination, sourceBuffer);
    }
    const unsigned short* const held = fields->buffer;
    fields->field_4 = Length(held);
}

void FEWideString::InitializeNarrow(const char* source) {
    Initialize();
    AssignNarrow(source);
    auto* const fields = static_cast<volatile FEWideString*>(this);
    const unsigned short* const held = fields->buffer;
    fields->field_4 = Length(held);
}

unsigned short* FEWideString::ReserveBuffer(unsigned units) {
    auto* const fields = static_cast<volatile FEWideString*>(this);
    if (units > fields->field_4) {
        SetLength(units);
    }
    return fields->buffer;
}

FEWideString* NFS_THISCALL FEWideString::InitializeStorage(FEWideString* string) {
    string->Initialize();
    return string;
}

void NFS_THISCALL FEWideString::DestroyStorage(FEWideString* string) {
    string->Destroy();
}

void NFS_THISCALL FEWideString::SetLengthStorage(FEWideString* string, unsigned units) {
    string->SetLengthBorrowed(&units);
}

FEWideString* NFS_THISCALL FEWideString::InitializeWideStorage(
    FEWideString* string, const unsigned short* source) {
    const unsigned short* const held =
        *static_cast<const unsigned short* const volatile*>(&source);
    string->InitializeWide(held);
    return string;
}

FEWideString* NFS_THISCALL FEWideString::CopyInitializeStorage(
    FEWideString* string, const FEWideString* source) {
    const FEWideString* const held =
        *static_cast<const FEWideString* const volatile*>(&source);
    string->CopyInitialize(held);
    return string;
}

FEWideString* NFS_THISCALL FEWideString::InitializeNarrowStorage(
    FEWideString* string, const char* source) {
    const char* const held = *static_cast<const char* const volatile*>(&source);
    string->InitializeNarrow(held);
    return string;
}

unsigned short* NFS_THISCALL FEWideString::ReserveBufferStorage(
    FEWideString* string, unsigned units) {
    const unsigned held = *static_cast<const volatile unsigned*>(&units);
    return string->ReserveBuffer(held);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b9170, nfs::frontend::FEWideString::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005b9170, nfs::frontend::FEWideString::InitializeStorage);
NFS_BIND_CODE(0x005b3230, nfs::frontend::FEWideString::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005b3230, nfs::frontend::FEWideString::DestroyStorage);
NFS_BIND_CODE(0x005b91c0, nfs::frontend::FEWideString::SetLengthStorage);
NFS_DIAGNOSTIC_CODE(0x005b91c0, nfs::frontend::FEWideString::SetLengthStorage);
NFS_BIND_CODE(0x005bff00, nfs::frontend::FEWideString::InitializeWideStorage);
NFS_DIAGNOSTIC_CODE(0x005bff00, nfs::frontend::FEWideString::InitializeWideStorage);
NFS_BIND_CODE(0x005bff70, nfs::frontend::FEWideString::CopyInitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005bff70, nfs::frontend::FEWideString::CopyInitializeStorage);
NFS_BIND_CODE(0x005b9180, nfs::frontend::FEWideString::InitializeNarrowStorage);
NFS_DIAGNOSTIC_CODE(0x005b9180, nfs::frontend::FEWideString::InitializeNarrowStorage);
NFS_BIND_CODE(0x005b9210, nfs::frontend::FEWideString::ReserveBufferStorage);
NFS_DIAGNOSTIC_CODE(0x005b9210, nfs::frontend::FEWideString::ReserveBufferStorage);
