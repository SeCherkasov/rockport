#pragma once

namespace nfs::video {

// Tables are borrowed from the decoder's external coefficient catalog.
struct Vp6QuantizerCatalog {
    const short* dc[2];
    const int* ac[2];
    const int* dcFirst[2];
    const int* dcSecond[2];
    const int* acFirst[2];
    const int* acSecond[2];
    const unsigned* weights;
};
struct Vp6QuantizerTables {
    const volatile unsigned* quality;
    short* repeated[3];
    int* reciprocal[2];
    int* first[2];
    int* second[2];
    int* weighted[2];
};
void BuildVp6QuantizerTables(Vp6QuantizerTables tables, const Vp6QuantizerCatalog& catalog);
int RoundVideoSample(float value);

struct Vp6HeaderState {
    unsigned width, height;
    int area, chromaArea;
    float frameRate;
};
struct MadHeaderState {
    int rate;
    float frameRate;
    unsigned width, height;
};
void ReadVp6Header(Vp6HeaderState& state, const unsigned char* header);
void ReadMadHeader(MadHeaderState& state, const unsigned char* header);
}
