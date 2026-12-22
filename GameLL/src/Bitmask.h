#pragma once
#include <stdint.h>
#include <iostream>
#include <cstdlib>
using Bitset = uint32_t;

class Bitmask {
public:
    Bitmask() : bits(0) {
    }

    Bitmask(const Bitset &i_bits) : bits(i_bits) {
    }

    Bitset getMask() const { return bits; }
    void setMask(const Bitset &i_bits) { bits = i_bits; }

    bool Matches(const Bitmask &i_bits, const Bitset &i_relevant = 0) const {
        static const bool trace = std::getenv("GAMELL_TRACE_MASKS") != nullptr;
        if (trace) std::cout << "[Matches] i_value: " << i_bits.getMask()
                << ", bits: " << bits
                << ", relevant: " << i_relevant << std::endl;
        return (i_relevant
                    ? ((i_bits.getMask() & i_relevant) == (bits & i_relevant))
                    : (i_bits.getMask() == bits));
    }

    bool getBit(const unsigned int &i_pos) const {
        return i_pos < 32 && ((bits & (Bitset{1} << i_pos)) != 0);
    }

    void turnOnBit(const unsigned int &i_pos) {
        if (i_pos < 32) bits |= Bitset{1} << i_pos;
    }

    void turnOnBits(const Bitset &i_bits) {
        bits |= i_bits;
    }

    void clearBit(const unsigned int &i_pos) {
        if (i_pos < 32) bits &= ~(Bitset{1} << i_pos);
    }

    void toggleBit(const unsigned int &i_pos) {
        if (i_pos < 32) bits ^= Bitset{1} << i_pos;
    }

    void Clear() { bits = 0; }

private:
    Bitset bits;
};
