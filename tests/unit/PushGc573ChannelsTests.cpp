#include "veyra/source/PushGc573Channels.h"
#include <cstdio>
using namespace veyra::source;
int main() {
    unsigned failures = 0;
    auto check = [&](bool ok, const char* name) { if (!ok) ++failures; std::printf("%s %s\n", ok ? "PASS" : "FAIL", name); };
    std::vector<int16_t> pcm;
    for (int f = 0; f < 480; ++f) for (int c = 0; c < 8; ++c) pcm.push_back(int16_t((c + 1) * 1000 + f));
    const auto original = pcm;
    const auto* bytes = reinterpret_cast<const uint8_t*>(pcm.data());
    std::vector<uint8_t> out, back;
    swapCentreLfe(bytes, pcm.size() * 2, out);
    const auto* s = reinterpret_cast<const int16_t*>(out.data());
    bool ok = out.size() == pcm.size() * 2;
    for (int f = 0; f < 480; ++f) for (int c = 0; c < 8; ++c)
        ok = ok && s[f * 8 + c] == original[size_t(f * 8 + (c == 2 ? 3 : c == 3 ? 2 : c))];
    check(ok, "only the centre and the subwoofer change places");
    check(pcm == original, "the driver's buffer is untouched");
    swapCentreLfe(out.data(), out.size(), back);
    check(std::memcmp(back.data(), bytes, back.size()) == 0, "twice is the original");
    swapCentreLfe(bytes, 21, out);
    check(out.size() == 21 && std::memcmp(out.data() + 16, bytes + 16, 5) == 0, "a partial frame is copied unchanged");
    swapCentreLfe(bytes, 0, out);
    check(out.empty(), "an empty block");
    std::vector<int16_t> one(8 * 480);
    for (int f = 0; f < 480; ++f) one[size_t(f * 8 + 3)] = 16384;
    Gc573Levels levels;
    levels.add(reinterpret_cast<const uint8_t*>(one.data()), one.size() * 2);
    check(levels.frames() == 480, "frames counted");
    const auto db = levels.take();
    bool isolated = std::abs(db[3] + 6.0206) < .001;
    for (size_t c = 0; c < 8; ++c) if (c != 3) isolated = isolated && db[c] == -120;
    check(isolated, "the level is on its own channel, in dBFS");
    check(levels.frames() == 0 && levels.take()[3] == -120, "taking the levels starts again");
    return failures ? 1 : 0;
}
