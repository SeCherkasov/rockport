#pragma once

namespace nfs::stl {

// 0x00425A80: cdecl; zero count returns null, otherwise the advanced end.
void* FillRecords_425a80(void* dest, unsigned count, const void* source);

// 0x00425B50: cdecl; zero count returns null, otherwise the advanced end.
void* FillRecords_425b50(void* dest, unsigned count, const void* source);


// cdecl record fills: zero count returns null, otherwise the advanced end.
// FillThreeWordRecords is registered at 0x0041DD00, 0x0041DDA0 and 0x006DD990.
void* FillThreeWordRecords(void* dest, unsigned count, const void* value);
void* FillElevenWordRecords(void* dest, unsigned count, const void* value);
void* FillTenWordRecords(void* dest, unsigned count, const void* value);
void* FillTwelveWordRecords(void* dest, unsigned count, const void* value);

void* FillSixWordRecords(void* dest, unsigned count, const void* value);
void* CopySixWordRecordsIntoStorage(const void* first, const void* last, void* dest);
unsigned* CopyFourWordRecordsIntoStorage(unsigned* first, unsigned* last, unsigned* dest);
void* AssignFourWordRecords(const void* first, const void* last, void* dest);

}  // namespace nfs::stl
