#pragma once
#include <vector>
#include <utility>
namespace ribbons
{
using Settings = std::vector<std::pair<const char*, float>>;
struct Preset { const char* name; Settings values; };

inline const char* const modelNames[]  = { "Vintage 44", "Classic 77", "Modern Active", "Studio Gold", "W.I.S.H Signature" };
inline const char* const noteNames[]   = { "1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4", "1/2T", "1/4D", "1/2", "1/2D", "1/1" };
inline const double      noteBeats[]   = { .125, 1.0 / 6, .25, 1.0 / 3, .375, .5, 2.0 / 3, .75, 1, 4.0 / 3, 1.5, 2, 3, 4 };

/** Neutral starting point that every preset is laid over. Input Gain, Output Volume and Zero Latency are never touched. */
inline const Settings& neutral()
{
    static const Settings s { { "ribbon", 0 }, { "body", 0 }, { "air", 0 }, { "presence", 0 }, { "proximity", 50 }, { "model", 4 }, { "pattern", 0 }, { "lowCut", 0 }, { "pad", 0 }, { "phase", 0 }, { "autoGain", 1 },
        { "rvOn", 0 }, { "rvMix", 14 }, { "rvSize", 45 }, { "rvDecay", 1.6f }, { "rvPre", 20 }, { "rvDamp", 50 }, { "rvWidth", 100 },
        { "dlOn", 0 }, { "dlMix", 12 }, { "dlTime", 350 }, { "dlNote", 8 }, { "dlSync", 1 }, { "dlFb", 25 }, { "dlFilter", 45 }, { "dlPing", 0 } };
    return s;
}
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Lead Vocal Gold",   { { "model", 4 }, { "ribbon", 85 }, { "body", 25 }, { "air", 45 }, { "presence", 38 }, { "proximity", 55 }, { "pattern", 1 }, { "lowCut", 1 }, { "rvOn", 1 }, { "rvMix", 13 }, { "rvSize", 38 }, { "rvDecay", 1.7f }, { "rvPre", 28 }, { "rvDamp", 38 }, { "dlOn", 1 }, { "dlMix", 7 }, { "dlNote", 8 }, { "dlFb", 22 }, { "dlFilter", 55 } } },
        { "Female Silk Vocal", { { "model", 2 }, { "ribbon", 90 }, { "body", 32 }, { "air", 60 }, { "presence", 22 }, { "proximity", 58 }, { "pattern", 1 }, { "lowCut", 1 }, { "rvOn", 1 }, { "rvMix", 16 }, { "rvSize", 45 }, { "rvDecay", 2.1f }, { "rvPre", 32 }, { "rvDamp", 32 }, { "dlOn", 1 }, { "dlMix", 6 }, { "dlNote", 7 }, { "dlFb", 24 }, { "dlFilter", 50 }, { "dlPing", 1 } } },
        { "Male Warm Vocal",   { { "model", 0 }, { "ribbon", 80 }, { "body", 30 }, { "air", 42 }, { "presence", 48 }, { "proximity", 50 }, { "lowCut", 1 }, { "rvOn", 1 }, { "rvMix", 10 }, { "rvSize", 30 }, { "rvDecay", 1.2f }, { "rvPre", 20 }, { "rvDamp", 55 } } },
        { "Acoustic Guitar",   { { "model", 3 }, { "ribbon", 80 }, { "body", 12 }, { "air", 48 }, { "presence", 25 }, { "proximity", 38 }, { "lowCut", 1 }, { "rvOn", 1 }, { "rvMix", 11 }, { "rvSize", 28 }, { "rvDecay", 1.0f }, { "rvPre", 8 }, { "rvDamp", 48 } } },
        { "Piano Ribbon",      { { "model", 1 }, { "ribbon", 75 }, { "body", 15 }, { "air", 38 }, { "presence", 20 }, { "proximity", 42 }, { "rvOn", 1 }, { "rvMix", 15 }, { "rvSize", 65 }, { "rvDecay", 2.2f }, { "rvPre", 18 }, { "rvDamp", 48 } } },
        { "Strings",           { { "model", 0 }, { "ribbon", 90 }, { "body", 20 }, { "air", 40 }, { "presence", 15 }, { "proximity", 35 }, { "rvOn", 1 }, { "rvMix", 22 }, { "rvSize", 78 }, { "rvDecay", 2.8f }, { "rvPre", 26 }, { "rvDamp", 45 } } },
        { "Podcast Clean",     { { "model", 3 }, { "ribbon", 70 }, { "body", 28 }, { "air", 30 }, { "presence", 45 }, { "proximity", 58 }, { "pattern", 1 }, { "lowCut", 1 } } },
        { "Dry No FX",         { { "autoGain", 0 } } } };
    return p;
}
inline const std::vector<Preset>& reverbPresets()
{
    static const std::vector<Preset> p {
        { "Small Room",   { { "rvSize", 14 }, { "rvDecay", .55f }, { "rvPre", 4 },  { "rvDamp", 50 }, { "rvWidth", 85 } } },
        { "Vocal Booth",  { { "rvSize", 3 },  { "rvDecay", .28f }, { "rvPre", 0 },  { "rvDamp", 68 }, { "rvWidth", 60 } } },
        { "Concert Hall", { { "rvSize", 72 }, { "rvDecay", 2.6f }, { "rvPre", 28 }, { "rvDamp", 46 }, { "rvWidth", 100 } } },
        { "Cathedral",    { { "rvSize", 100 },{ "rvDecay", 6.0f }, { "rvPre", 45 }, { "rvDamp", 58 }, { "rvWidth", 100 } } },
        { "Plate Gold",   { { "rvSize", 24 }, { "rvDecay", 1.9f }, { "rvPre", 12 }, { "rvDamp", 14 }, { "rvWidth", 100 } } } };
    return p;
}
} // namespace ribbons
