#pragma once
#include <vector>
#include <cstdint>
#include <string>
#include <sstream>
#include <iomanip>
#include <cassert>

// Genome bit layout (fixed offsets)
// First 4 bits: format/version (allow future changes)
// Following fields (example offsets; changeable but must remain consistent)
// offset in bits (start at 0 for MSB of first byte)

namespace genome {
    constexpr int VERSION_OFFSET = 0;   // 4 bits
    constexpr int VERSION_BITS   = 4;

    // After version, fields positions (immediately after)
    constexpr int OFFSET = VERSION_OFFSET + VERSION_BITS; // start here

    // Define fields with sizes
    constexpr int SIZE_BITS = 7; // 0..127
    constexpr int SPEED_BITS = 6; // 0..63
    constexpr int REPRO_BITS = 5; // 0..31
    constexpr int AGING_BITS = 8; // 0..255 (but decode into sensible lifetime)
    constexpr int MATURA_BITS = 6; // 0..63

    // sensory
    constexpr int VISION_DIST_BITS = 8;
    constexpr int VISION_ANGLE_BITS = 7;
    constexpr int TACTO_BITS = 6;
    constexpr int AUDIO_BITS = 6;
    constexpr int OLFACTION_BITS = 6;

    // neural spec
    constexpr int NN_HIDDEN_PROP_BITS = 4; // proportion
    constexpr int NN_LAYERS_BITS = 2; // 0..3 -> 1..4 hidden layers
    constexpr int NN_NEURONS_BITS = 7; // 0..127 total neurons

    // color - we'll use 9 bits (3x3) indexing a small palette OR store 24 bits if desired
    constexpr int COLOR_PALETTE_BITS = 9;

    // convenience: compute offsets
    constexpr int VERSION_FIELD_START = VERSION_OFFSET;
    constexpr int SIZE_FIELD_START = OFFSET;
    constexpr int SPEED_FIELD_START = SIZE_FIELD_START + SIZE_BITS;
    constexpr int REPRO_FIELD_START = SPEED_FIELD_START + SPEED_BITS;
    constexpr int AGING_FIELD_START = REPRO_FIELD_START + REPRO_BITS;
    constexpr int MATURA_FIELD_START = AGING_FIELD_START + AGING_BITS;

    constexpr int VISION_DIST_START = MATURA_FIELD_START + MATURA_BITS;
    constexpr int VISION_ANGLE_START = VISION_DIST_START + VISION_DIST_BITS;
    constexpr int TACTO_START = VISION_ANGLE_START + VISION_ANGLE_BITS;
    constexpr int AUDIO_START = TACTO_START + TACTO_BITS;
    constexpr int OLFACTION_START = AUDIO_START + AUDIO_BITS;

    constexpr int NN_HIDDEN_PROP_START = OLFACTION_START + OLFACTION_BITS;
    constexpr int NN_LAYERS_START = NN_HIDDEN_PROP_START + NN_HIDDEN_PROP_BITS;
    constexpr int NN_NEURONS_START = NN_LAYERS_START + NN_LAYERS_BITS;

    constexpr int COLOR_START = NN_NEURONS_START + NN_NEURONS_BITS;

    // total bits required (rounded up to full bytes)
    constexpr int TOTAL_BITS = COLOR_START + COLOR_PALETTE_BITS;
    constexpr int TOTAL_BYTES = (TOTAL_BITS + 7) / 8;

    // helper bit read/write (MSB-first within bytes)
    inline uint32_t readBits(const std::vector<uint8_t>& data, int startBit, int n) {
        assert(n <= 32);
        uint32_t value = 0;
        for (int i = 0; i < n; ++i) {
            int bitIndex = startBit + i;
            int byteIndex = bitIndex / 8;
            int bitInByte = 7 - (bitIndex % 8); // MSB-first
            if (byteIndex >= (int)data.size()) break;
            uint8_t b = data[byteIndex];
            int bit = (b >> bitInByte) & 1;
            value = (value << 1) | bit;
        }
        return value;
    }

    inline void writeBits(std::vector<uint8_t>& data, int startBit, int n, uint32_t value) {
        for (int i = 0; i < n; ++i) {
            int bitIndex = startBit + (n - 1 - i); // write MSB first
            int byteIndex = bitIndex / 8;
            int bitInByte = 7 - (bitIndex % 8);
            if (byteIndex >= (int)data.size()) data.resize(byteIndex + 1, 0);
            uint8_t mask = (1 << bitInByte);
            if ((value >> i) & 1) data[byteIndex] |= mask; else data[byteIndex] &= ~mask;
        }
    }
}

// Genome wrapper type
struct Genome {
    std::vector<uint8_t> data; // stores TOTAL_BYTES bytes

    Genome() { data.resize(genome::TOTAL_BYTES, 0); }

    static Genome example() {
        Genome g;
        // set version = 1 (first 4 bits)
        genome::writeBits(g.data, genome::VERSION_FIELD_START, genome::VERSION_BITS, 1);
        // reasonable default values (normalized to domain ranges below)
        genome::writeBits(g.data, genome::SIZE_FIELD_START, genome::SIZE_BITS, 20); // size ~ 20
        genome::writeBits(g.data, genome::SPEED_FIELD_START, genome::SPEED_BITS, 18); // speed moderate
        genome::writeBits(g.data, genome::REPRO_FIELD_START, genome::REPRO_BITS, 6);
        // aging value: choose a moderate lifetime mapping later; store 30 here (was 120 before)
        genome::writeBits(g.data, genome::AGING_FIELD_START, genome::AGING_BITS, 30);
        genome::writeBits(g.data, genome::MATURA_FIELD_START, genome::MATURA_BITS, 20);
        genome::writeBits(g.data, genome::VISION_DIST_START, genome::VISION_DIST_BITS, 48);
        genome::writeBits(g.data, genome::VISION_ANGLE_START, genome::VISION_ANGLE_BITS, 60);
        genome::writeBits(g.data, genome::TACTO_START, genome::TACTO_BITS, 10);
        genome::writeBits(g.data, genome::AUDIO_START, genome::AUDIO_BITS, 6);
        genome::writeBits(g.data, genome::OLFACTION_START, genome::OLFACTION_BITS, 6);
        genome::writeBits(g.data, genome::NN_HIDDEN_PROP_START, genome::NN_HIDDEN_PROP_BITS, 6);
        genome::writeBits(g.data, genome::NN_LAYERS_START, genome::NN_LAYERS_BITS, 1);
        genome::writeBits(g.data, genome::NN_NEURONS_START, genome::NN_NEURONS_BITS, 24);
        genome::writeBits(g.data, genome::COLOR_START, genome::COLOR_PALETTE_BITS, 0x1AB);
        return g;
    }

    uint32_t version() const { return genome::readBits(data, genome::VERSION_FIELD_START, genome::VERSION_BITS); }
    uint32_t size() const { return genome::readBits(data, genome::SIZE_FIELD_START, genome::SIZE_BITS); }
    uint32_t speed() const { return genome::readBits(data, genome::SPEED_FIELD_START, genome::SPEED_BITS); }
    uint32_t reproductionSpeed() const { return genome::readBits(data, genome::REPRO_FIELD_START, genome::REPRO_BITS); }
    uint32_t aging() const { return genome::readBits(data, genome::AGING_FIELD_START, genome::AGING_BITS); }
    uint32_t maturation() const { return genome::readBits(data, genome::MATURA_FIELD_START, genome::MATURA_BITS); }
    uint32_t visionDist() const { return genome::readBits(data, genome::VISION_DIST_START, genome::VISION_DIST_BITS); }
    uint32_t visionAngle() const { return genome::readBits(data, genome::VISION_ANGLE_START, genome::VISION_ANGLE_BITS); }
    uint32_t tacto() const { return genome::readBits(data, genome::TACTO_START, genome::TACTO_BITS); }
    uint32_t audio() const { return genome::readBits(data, genome::AUDIO_START, genome::AUDIO_BITS); }
    uint32_t olfaction() const { return genome::readBits(data, genome::OLFACTION_START, genome::OLFACTION_BITS); }
    uint32_t nnHiddenProp() const { return genome::readBits(data, genome::NN_HIDDEN_PROP_START, genome::NN_HIDDEN_PROP_BITS); }
    uint32_t nnLayers() const { return genome::readBits(data, genome::NN_LAYERS_START, genome::NN_LAYERS_BITS); }
    uint32_t nnNeurons() const { return genome::readBits(data, genome::NN_NEURONS_START, genome::NN_NEURONS_BITS); }
    uint32_t colorPaletteIndex() const { return genome::readBits(data, genome::COLOR_START, genome::COLOR_PALETTE_BITS); }

    std::string toString() const {
        std::ostringstream ss;
        ss << "version=" << version() << " ";
        ss << "size=" << size() << " ";
        ss << "speed=" << speed() << " ";
        ss << "repro=" << reproductionSpeed() << " ";
        ss << "aging=" << aging() << " ";
        ss << "maturation=" << maturation() << " ";
        ss << "vision_dist=" << visionDist() << " ";
        ss << "vision_angle=" << visionAngle() << " ";
        ss << "nn_neurons=" << nnNeurons();
        return ss.str();
    }

    // mutate bits: flip each bit with probability p
    void mutate(float p) {
        // simple RNG - user should replace with better RNG
        for (size_t byte=0; byte<data.size(); ++byte) {
            for (int bit=0; bit<8; ++bit) {
                float r = (rand() / (float)RAND_MAX);
                if (r < p) {
                    data[byte] ^= (1u << bit);
                }
            }
        }
    }

    std::string hexDump() const {
        std::ostringstream ss;
        for (auto b : data) ss << std::hex << std::setw(2) << std::setfill('0') << (int)b;
        return ss.str();
    }
};