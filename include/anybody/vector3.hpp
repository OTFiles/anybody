#pragma once

#include <cmath>
#include <iostream>

namespace anybody {

class Vector3 {
public:
    double x, y, z;

    Vector3() : x(0), y(0), z(0) {}
    Vector3(double x, double y, double z) : x(x), y(y), z(z) {}

    // Arithmetic operators
    Vector3 operator+(const Vector3& other) const {
        return {x + other.x, y + other.y, z + other.z};
    }

    Vector3 operator-(const Vector3& other) const {
        return {x - other.x, y - other.y, z - other.z};
    }

    Vector3 operator*(double scalar) const {
        return {x * scalar, y * scalar, z * scalar};
    }

    Vector3 operator/(double scalar) const {
        return {x / scalar, y / scalar, z / scalar};
    }

    Vector3& operator+=(const Vector3& other) {
        x += other.x; y += other.y; z += other.z;
        return *this;
    }

    Vector3& operator-=(const Vector3& other) {
        x -= other.x; y -= other.y; z -= other.z;
        return *this;
    }

    // Unary minus
    Vector3 operator-() const {
        return {-x, -y, -z};
    }

    // Dot product
    double dot(const Vector3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }

    // Cross product
    Vector3 cross(const Vector3& other) const {
        return {
            y * other.z - z * other.y,
            z * other.x - x * other.z,
            x * other.y - y * other.x
        };
    }

    // Squared length
    double length_sq() const {
        return x * x + y * y + z * z;
    }

    // Length
    double length() const {
        return std::sqrt(length_sq());
    }

    // Normalized
    Vector3 normalized() const {
        double len = length();
        if (len == 0) return {0, 0, 0};
        return *this / len;
    }

    // Distance to another vector
    double distance_to(const Vector3& other) const {
        return (*this - other).length();
    }

    friend std::ostream& operator<<(std::ostream& os, const Vector3& v) {
        os << "(" << v.x << ", " << v.y << ", " << v.z << ")";
        return os;
    }
};

// Scalar * Vector3
inline Vector3 operator*(double scalar, const Vector3& v) {
    return v * scalar;
}

} // namespace anybody
