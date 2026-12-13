#pragma once

#include <array>
#include <cstdint>
#include <ostream>


class Color
{
    uint8_t hue;

public:
    Color(uint8_t hue);

    uint8_t getHue() const;
    std::array<uint8_t, 3> toRGB() const;

    bool operator==(const Color& other) const;
    bool operator!=(const Color& other) const;
    bool operator< (const Color& other) const;
    bool operator> (const Color& other) const;
    bool operator<=(const Color& other) const;
    bool operator>=(const Color& other) const;

    Color operator+(const Color& other) const;
    Color operator-(const Color& other) const;
};
std::ostream& operator<<(std::ostream& os, const Color& c);
