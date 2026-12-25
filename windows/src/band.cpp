// The FM and AM band plans per region, shared by Windows and Linux (FmBand.kt on Android).
#include "util.hpp"
#include <atomic>
#include <cmath>
#include <cstdlib>

namespace band {
namespace {
struct Plan {
    const char *name;                     // in Settings
    int fmMin, fmMax;                     // what you may type
    int fmFirst, fmLast, fmStep;          // the channels the arrows step through
    int fmExtra;                          // one more channel below fmFirst, 0 = none
    int amFirst, amLast, amStep;
    int deemphasisUs;
};

// In the order of Region.
const Plan PLANS[REGIONS] = {
    {"Americas (AM 10 kHz steps)", 87750000, 107900000, 87900000, 107900000, 200000, 87750000, 530000, 1700000, 10000, 75},
    {"Europe and most of the world (AM 9 kHz steps)", 87500000, 108000000, 87500000, 108000000, 100000, 0, 531000, 1602000, 9000, 50},
    {"Japan (FM 76-99 MHz, AM 9 kHz steps)", 76000000, 99000000, 76000000, 99000000, 100000, 0, 531000, 1602000, 9000, 50},
    {"Brazil (FM 76-108 MHz, AM 10 kHz steps)", 76000000, 108000000, 76100000, 107900000, 200000, 0, 530000, 1700000, 10000, 75},
};
std::atomic<int> g_region{AMERICAS};

const Plan &plan() { return PLANS[g_region]; }

bool validIn(const Plan &p, int hz) {
    if (isAm(hz)) return hz >= p.amFirst && hz <= p.amLast && (hz - p.amFirst) % p.amStep == 0;
    return hz >= p.fmMin && hz <= p.fmMax;
}

std::vector<int> channels(const Plan &p, bool am) {
    std::vector<int> v;
    if (am) {
        for (int f = p.amFirst; f <= p.amLast; f += p.amStep) v.push_back(f);
    } else {
        if (p.fmExtra) v.push_back(p.fmExtra);
        for (int f = p.fmFirst; f <= p.fmLast; f += p.fmStep) v.push_back(f);
    }
    return v;
}
}  // namespace

int knownRegion(int region) { return region >= 0 && region < REGIONS ? region : AMERICAS; }
void setRegion(int region) { g_region = knownRegion(region); }
int region() { return g_region; }
std::vector<std::string> regionNames() {
    std::vector<std::string> names;
    for (const Plan &p : PLANS) names.push_back(p.name);
    return names;
}
int deemphasisUs() { return plan().deemphasisUs; }

std::string mhzText(int hz) { return hz % 100000 == 0 ? fmt("%.1f", hz / 1e6) : fmt("%.2f", hz / 1e6); }
std::string freqText(int hz) { return isAm(hz) ? fmt("%d", hz / 1000) : mhzText(hz); }
std::string bandText(int hz) { return freqText(hz) + (isAm(hz) ? " AM" : " FM"); }
std::string typingHelp() {
    const Plan &p = plan();
    return "Enter FM " + mhzText(p.fmMin) + "\xE2\x80\x93" + mhzText(p.fmMax) + " MHz, or AM " + freqText(p.amFirst) +
           "\xE2\x80\x93" + freqText(p.amLast) + fmt(" kHz (%d kHz steps).", p.amStep / 1000);
}

int step(int hz, bool up) {
    const std::vector<int> list = channels(plan(), isAm(hz));
    if (up) {
        for (int f : list) if (f > hz) return f;
        return list.front();
    }
    for (auto it = list.rbegin(); it != list.rend(); ++it) if (*it < hz) return *it;
    return list.back();
}
bool valid(int hz) { return validIn(plan(), hz); }
bool validAnywhere(int hz) {
    for (const Plan &p : PLANS) if (validIn(p, hz)) return true;
    return false;
}
int parseTyped(const std::string &text) {
    std::string t = trim(text);
    for (auto &c : t) if (c == ',') c = '.';
    if (t.empty()) return -1;
    char *end = nullptr;
    double v = strtod(t.c_str(), &end);
    if (end == t.c_str() || *end) return -1;
    int hz = -1;
    if (v >= 100.0 && v < 10000.0 && v >= plan().amFirst / 1000 - 50) hz = (int)lround(v) * 1000;
    else if (v >= 1.0 && v < 1000.0) hz = (int)lround(v * 20) * 50000;
    return hz > 0 && valid(hz) ? hz : -1;
}
}  // namespace band
