#pragma once
namespace nfs::car {
class SkinPaletteQuantizer {
public:
    void Initialize(const unsigned* picture, int lengthBytes, int networkCount, int sampleFactor);
    void Learn();
    void BuildIndex();
    int Search(int blue, int green, int red, int alpha) const;
    int rows[256][5]{};
    int count{};
private:
    int Contest(const int (&channels)[4]);
    unsigned debt_[256]{}, credit_[256]{};
    int index_[256]{};
    const unsigned* picture_{};
    int length_{}, factor_{};
};
}
