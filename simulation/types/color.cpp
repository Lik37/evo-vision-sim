#include "color.h"

#include <array>
#include <cstdint>


Color::Color(uint8_t hue) : hue(hue) {}

uint8_t Color::getHue() const { return hue; }

bool Color::operator==(const Color& other) const {
    return hue == other.hue;
}
bool Color::operator!=(const Color& other) const {
    return hue != other.hue;
}
bool Color::operator<(const Color& other) const {
    return hue < other.hue;
}
bool Color::operator>(const Color& other) const {
    return hue > other.hue;
}
bool Color::operator<=(const Color& other) const {
    return hue <= other.hue;
}
bool Color::operator>=(const Color& other) const {
    return hue >= other.hue;
}
Color Color::operator+(const Color& other) const {
    return Color(hue + other.hue);
}
Color Color::operator-(const Color& other) const {
    return Color(hue - other.hue);
}

std::ostream& operator<<(std::ostream& os, const Color& c) {
    os << static_cast<int>(c.getHue());
    return os;
}


std::array<uint8_t, 3> Color::toRGB() const {
    const uint8_t REGION_SIZE = 43;

    uint8_t region = hue / REGION_SIZE;
    uint8_t shift = (hue % REGION_SIZE) * 6;

    uint8_t u = shift;
    uint8_t d = 255 - shift;

    switch (region) {
        case 0:  return {255, u, 0};
        case 1:  return {d, 255, 0};
        case 2:  return {0, 255, u};
        case 3:  return {0, d, 255};
        case 4:  return {u, 0, 255};
        default: return {255, 0, d};
    }
}
