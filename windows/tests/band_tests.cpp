// Unit tests for the band plans (band.cpp) and the region setting, shared by Windows and Linux.
#include "store.hpp"
#include "util.hpp"
#include <cstdio>
#include <string>

static int g_fail = 0, g_pass = 0;
#define CHECK(c) do { if (c) g_pass++; else { g_fail++; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
#define EQ(a, b) do { auto x_ = (a); decltype(x_) y_ = (b); if (x_ == y_) g_pass++; else { g_fail++; \
    std::printf("FAIL %s:%d  %s != %s\n", __FILE__, __LINE__, #a, #b); } } while (0)

static void americasTests() {
    band::setRegion(band::AMERICAS);
    EQ(band::parseTyped("1260"), 1260000);
    EQ(band::parseTyped("828"), -1);
    EQ(band::parseTyped("87.75"), 87750000);
    EQ(band::parseTyped("108.0"), -1);
    EQ(band::step(530000, false), 1700000);
    EQ(band::step(1700000, true), 530000);
    EQ(band::step(820000, true), 830000);
    EQ(band::step(87750000, true), 87900000);
    EQ(band::step(107900000, true), 87750000);
    EQ(band::deemphasisUs(), 75);
}

static void worldTests() {
    band::setRegion(band::WORLD);
    EQ(band::parseTyped("828"), 828000);
    EQ(band::parseTyped("830"), -1);
    EQ(band::parseTyped("531"), 531000);
    EQ(band::parseTyped("1602"), 1602000);
    EQ(band::parseTyped("1611"), -1);
    EQ(band::parseTyped("100,7"), 100700000);
    EQ(band::parseTyped("87.5"), 87500000);
    EQ(band::parseTyped("108"), 108000000);
    EQ(band::step(819000, true), 828000);
    EQ(band::step(828000, true), 837000);
    EQ(band::step(828000, false), 819000);
    EQ(band::step(1602000, true), 531000);
    EQ(band::step(100700000, true), 100800000);
    EQ(band::step(108000000, true), 87500000);
    EQ(band::deemphasisUs(), 50);
}

static void japanAndBrazilTests() {
    band::setRegion(band::JAPAN);
    EQ(band::parseTyped("76.1"), 76100000);
    EQ(band::parseTyped("99.1"), -1);
    EQ(band::parseTyped("594"), 594000);
    EQ(band::deemphasisUs(), 50);
    band::setRegion(band::BRAZIL);
    EQ(band::parseTyped("108"), 108000000);
    EQ(band::parseTyped("540"), 540000);
    EQ(band::step(107900000, true), 76100000);
    EQ(band::deemphasisUs(), 75);
}

static void regionTests() {
    band::setRegion(99);
    EQ(band::region(), (int)band::AMERICAS);
    band::setRegion(band::AMERICAS);
    CHECK(!band::valid(828000));
    CHECK(band::validAnywhere(828000));
    CHECK(band::validAnywhere(830000));
    CHECK(!band::validAnywhere(829000));
    EQ((int)band::regionNames().size(), (int)band::REGIONS);
}

// Runs in the settings folder of whoever starts it, so it puts the old settings back.
static void settingsTests() {
    Settings before;
    before.load();
    Settings s = before;
    s.region = band::WORLD;
    s.freqHz = 828000;
    Preset european, american;
    european.freqHz = 828000;
    american.freqHz = 1260000;
    s.presets = {european, american};
    s.save();
    Settings world;
    world.load();
    EQ(world.region, (int)band::WORLD);
    EQ(band::region(), (int)band::WORLD);
    EQ(world.freqHz, 828000);
    EQ((int)world.presets.size(), 2);

    world.region = band::AMERICAS;
    world.save();
    Settings americas;
    americas.load();
    EQ(band::region(), (int)band::AMERICAS);
    EQ((int)americas.presets.size(), 2);
    before.save();
}

#ifdef _WIN32
int wmain() {
#else
int main() {
#endif
    americasTests();
    worldTests();
    japanAndBrazilTests();
    regionTests();
    settingsTests();
    std::printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
