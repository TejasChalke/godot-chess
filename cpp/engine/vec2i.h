#ifndef VEC2I_H
#define VEC2I_H

struct Vec2i {
    int x, y;

    Vec2i(int _x, int _y) : x(_x), y(_y) {}

    bool operator==(const Vec2i& other) const {
        return x == other.x && y == other.y;
    }

    Vec2i operator-() const {
        return Vec2i(-x, -y);
    }
};

#endif