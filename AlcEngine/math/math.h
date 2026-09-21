#pragma once

#include <cmath>
#include <cstdint>
#include <limits>
#include <algorithm>
#include <cfloat>

namespace alc {

// --------------------- Utilities ---------------------
constexpr float kPi = 3.14159265358979323846f;
constexpr float kEpsilon = 1e-6f;

constexpr float radians(float degrees) { return degrees * (kPi / 180.0f); }
constexpr float degrees(float radians) { return radians * (180.0f / kPi); }

template <typename T>
constexpr T clamp(T v, T lo, T hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

// --------------------- vec2 ---------------------
struct vec2 {
    float x, y;
    constexpr vec2() : x(0), y(0) {}
    constexpr vec2(float x_, float y_) : x(x_), y(y_) {}

    float& operator[](int i) { return i == 0 ? x : y; }
    const float& operator[](int i) const { return i == 0 ? x : y; }

    // Unary minus
    constexpr vec2 operator-() const { return {-x, -y}; }

    // Arithmetic
    constexpr vec2 operator+(const vec2& o) const { return {x + o.x, y + o.y}; }
    constexpr vec2 operator-(const vec2& o) const { return {x - o.x, y - o.y}; }
    constexpr vec2 operator*(float s) const { return {x * s, y * s}; }
    constexpr vec2 operator/(float s) const { return {x / s, y / s}; }

    vec2& operator+=(const vec2& o) { x += o.x; y += o.y; return *this; }
    vec2& operator-=(const vec2& o) { x -= o.x; y -= o.y; return *this; }
    vec2& operator*=(float s) { x *= s; y *= s; return *this; }
    vec2& operator/=(float s) { x /= s; y /= s; return *this; }
};

inline constexpr vec2 operator*(float s, const vec2& v) { return v * s; }

inline float dot(const vec2& a, const vec2& b) { return a.x*b.x + a.y*b.y; }
inline float length(const vec2& v) { return std::sqrt(dot(v, v)); }
inline vec2 normalize(const vec2& v) {
    float len = length(v); return (len > kEpsilon) ? (v / len) : vec2{};
}

// --------------------- vec3 ---------------------
struct vec3 {
    float x, y, z;
    constexpr vec3() : x(0), y(0), z(0) {}
    constexpr vec3(float v) : x(v), y(v), z(v) {}
    constexpr vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    float& operator[](int i) { return i==0?x:(i==1?y:z); }
    const float& operator[](int i) const { return i==0?x:(i==1?y:z); }

    // Unary minus
    constexpr vec3 operator-() const { return {-x, -y, -z}; }

    // Arithmetic
    constexpr vec3 operator+(const vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr vec3 operator-(const vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    constexpr vec3 operator/(float s) const { return {x / s, y / s, z / s}; }

    vec3& operator+=(const vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    vec3& operator-=(const vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
    vec3& operator/=(float s) { x /= s; y /= s; z /= s; return *this; }
};

inline constexpr vec3 operator*(float s, const vec3& v) { return v * s; }

inline float dot(const vec3& a, const vec3& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline vec3 cross(const vec3& a, const vec3& b) {
    return { a.y*b.z - a.z*b.y,
             a.z*b.x - a.x*b.z,
             a.x*b.y - a.y*b.x };
}
inline float length(const vec3& v) { return std::sqrt(dot(v, v)); }
inline vec3 normalize(const vec3& v) {
    float len = length(v); return (len > kEpsilon) ? (v / len) : vec3{};
}
inline constexpr vec3 lerp(const vec3& a, const vec3& b, float t) {
    return { a.x + (b.x - a.x) * t,
    a.y + (b.y - a.y) * t,
    a.z + (b.z - a.z) * t };
}

inline vec3 abs(const vec3& v) { return { std::abs(v.x), std::abs(v.y), std::abs(v.z) }; }

// --------------------- vec4 ---------------------
struct vec4 {
    float x, y, z, w;
    constexpr vec4() : x(0), y(0), z(0), w(0) {}
    constexpr vec4(float v) : x(v), y(v), z(v), w(v) {}
    constexpr vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    constexpr vec4(const vec3& v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}

    float& operator[](int i) { return i==0?x:(i==1?y:(i==2?z:w)); }
    const float& operator[](int i) const { return i==0?x:(i==1?y:(i==2?z:w)); }

    // Unary minus
    constexpr vec4 operator-() const { return {-x, -y, -z, -w}; }

    // Arithmetic
    constexpr vec4 operator+(const vec4& o) const { return {x + o.x, y + o.y, z + o.z, w + o.w}; }
    constexpr vec4 operator-(const vec4& o) const { return {x - o.x, y - o.y, z - o.z, w - o.w}; }
    constexpr vec4 operator*(float s) const { return {x * s, y * s, z * s, w * s}; }
    constexpr vec4 operator/(float s) const { return {x / s, y / s, z / s, w / s}; }

    vec4& operator+=(const vec4& o) { x += o.x; y += o.y; z += o.z; w += o.w; return *this; }
    vec4& operator-=(const vec4& o) { x -= o.x; y -= o.y; z -= o.z; w -= o.w; return *this; }
    vec4& operator*=(float s) { x *= s; y *= s; z *= s; w *= s; return *this; }
    vec4& operator/=(float s) { x /= s; y /= s; z /= s; w /= s; return *this; }
};

inline constexpr vec4 operator*(float s, const vec4& v) { return v * s; }
inline float dot(const vec4& a, const vec4& b) { return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w; }
inline float length(const vec4& v) { return std::sqrt(dot(v, v)); }
inline vec4 normalize(const vec4& v) {
    float len = length(v); return (len > kEpsilon) ? (v / len) : vec4{};
}

// --------------------- mat3 (3x3, column-major) ---------------------
struct mat3 {
    // data is column-major: m[c*3 + r]
    float m[9]{};

    static mat3 identity() {
        mat3 r; r.m[0]=1; r.m[4]=1; r.m[8]=1; return r;
    }

    float& operator()(int r, int c) { return m[c*3 + r]; }
    const float& operator()(int r, int c) const { return m[c*3 + r]; }

    static mat3 from_columns(const vec3& c0, const vec3& c1, const vec3& c2) {
        mat3 r; r(0,0)=c0.x; r(1,0)=c0.y; r(2,0)=c0.z;
               r(0,1)=c1.x; r(1,1)=c1.y; r(2,1)=c1.z;
               r(0,2)=c2.x; r(1,2)=c2.y; r(2,2)=c2.z; return r;
    }
};

inline mat3 operator*(const mat3& A, const mat3& B) {
    mat3 R{};
    for (int c=0; c<3; ++c)
        for (int r=0; r<3; ++r) {
            R(r,c) = 0;
            for (int k=0; k<3; ++k) R(r,c) += A(r,k) * B(k,c);
        }
    return R;
}

inline vec3 operator*(const mat3& A, const vec3& v) {
    return {
        A(0,0)*v.x + A(0,1)*v.y + A(0,2)*v.z,
        A(1,0)*v.x + A(1,1)*v.y + A(1,2)*v.z,
        A(2,0)*v.x + A(2,1)*v.y + A(2,2)*v.z
    };
}

inline mat3 transpose(const mat3& A) {
    mat3 R{};
    for (int r=0;r<3;++r) for(int c=0;c<3;++c) R(r,c) = A(c,r);
    return R;
}

inline float determinant(const mat3& A) {
    return A(0,0)*(A(1,1)*A(2,2)-A(1,2)*A(2,1))
         - A(0,1)*(A(1,0)*A(2,2)-A(1,2)*A(2,0))
         + A(0,2)*(A(1,0)*A(2,1)-A(1,1)*A(2,0));
}

inline mat3 inverse(const mat3& A) {
    float det = determinant(A);
    if (std::fabs(det) <= kEpsilon) return mat3{}; // singular -> zero matrix
    float inv = 1.0f/det;
    mat3 R{};
    R(0,0) =  (A(1,1)*A(2,2) - A(1,2)*A(2,1))*inv;
    R(0,1) = -(A(0,1)*A(2,2) - A(0,2)*A(2,1))*inv;
    R(0,2) =  (A(0,1)*A(1,2) - A(0,2)*A(1,1))*inv;

    R(1,0) = -(A(1,0)*A(2,2) - A(1,2)*A(2,0))*inv;
    R(1,1) =  (A(0,0)*A(2,2) - A(0,2)*A(2,0))*inv;
    R(1,2) = -(A(0,0)*A(1,2) - A(0,2)*A(1,0))*inv;

    R(2,0) =  (A(1,0)*A(2,1) - A(1,1)*A(2,0))*inv;
    R(2,1) = -(A(0,0)*A(2,1) - A(0,1)*A(2,0))*inv;
    R(2,2) =  (A(0,0)*A(1,1) - A(0,1)*A(1,0))*inv;
    return R;
}

inline mat3 abs(const mat3& A) {
    mat3 result;
    for (int c = 0; c < 3; ++c)
        for (int r = 0; r < 3; ++r)
            result(r,c) = std::abs(A(r,c));
    return result;
}

// --------------------- mat4 (4x4, column-major) ---------------------
struct mat4 {
    float m[16]{}; // column-major: m[c*4 + r]

    static mat4 identity() {
        mat4 r; r.m[0]=1; r.m[5]=1; r.m[10]=1; r.m[15]=1; return r;
    }

    float& operator()(int r, int c) { return m[c*4 + r]; }
    const float& operator()(int r, int c) const { return m[c*4 + r]; }

    static mat4 from_columns(const vec4& c0, const vec4& c1, const vec4& c2, const vec4& c3) {
        mat4 r; r(0,0)=c0.x; r(1,0)=c0.y; r(2,0)=c0.z; r(3,0)=c0.w;
               r(0,1)=c1.x; r(1,1)=c1.y; r(2,1)=c1.z; r(3,1)=c1.w;
               r(0,2)=c2.x; r(1,2)=c2.y; r(2,2)=c2.z; r(3,2)=c2.w;
               r(0,3)=c3.x; r(1,3)=c3.y; r(2,3)=c3.z; r(3,3)=c3.w; return r;
    }

    // Build from rows (row-major inputs) but stored column-major internally
    static mat4 from_rows(const vec4& r0, const vec4& r1, const vec4& r2, const vec4& r3) {
        mat4 r;
        r(0,0) = r0.x; r(1,0) = r1.x; r(2,0) = r2.x; r(3,0) = r3.x;
        r(0,1) = r0.y; r(1,1) = r1.y; r(2,1) = r2.y; r(3,1) = r3.y;
        r(0,2) = r0.z; r(1,2) = r1.z; r(2,2) = r2.z; r(3,2) = r3.z;
        r(0,3) = r0.w; r(1,3) = r1.w; r(2,3) = r2.w; r(3,3) = r3.w;
        return r;
    }

    static mat3 to_mat3(const mat4& m) {
        mat3 r;
        r(0, 0) = m(0, 0); r(0, 1) = m(0, 1); r(0, 2) = m(0, 2);
        r(1, 0) = m(1, 0); r(1, 1) = m(1, 1); r(1, 2) = m(1, 2);
        r(2, 0) = m(2, 0); r(2, 1) = m(2, 1); r(2, 2) = m(2, 2);
        return r;
    }
};

inline mat4 operator*(const mat4& A, const mat4& B) {
    mat4 R{};
    for (int c=0; c<4; ++c)
        for (int r=0; r<4; ++r) {
            R(r,c) = 0;
            for (int k=0; k<4; ++k) R(r,c) += A(r,k) * B(k,c);
        }
    return R;
}

inline vec4 operator*(const mat4& A, const vec4& v) {
    return {
        A(0,0)*v.x + A(0,1)*v.y + A(0,2)*v.z + A(0,3)*v.w,
        A(1,0)*v.x + A(1,1)*v.y + A(1,2)*v.z + A(1,3)*v.w,
        A(2,0)*v.x + A(2,1)*v.y + A(2,2)*v.z + A(2,3)*v.w,
        A(3,0)*v.x + A(3,1)*v.y + A(3,2)*v.z + A(3,3)*v.w
    };
}

inline mat4 transpose(const mat4& A) {
    mat4 R{};
    for (int r=0;r<4;++r) for(int c=0;c<4;++c) R(r,c) = A(c,r);
    return R;
}

inline float determinant(const mat4& a) {
    // Laplace expansion optimized for 4x4
    float a0 = a(0,0)*a(1,1) - a(0,1)*a(1,0);
    float a1 = a(0,0)*a(1,2) - a(0,2)*a(1,0);
    float a2 = a(0,0)*a(1,3) - a(0,3)*a(1,0);
    float a3 = a(0,1)*a(1,2) - a(0,2)*a(1,1);
    float a4 = a(0,1)*a(1,3) - a(0,3)*a(1,1);
    float a5 = a(0,2)*a(1,3) - a(0,3)*a(1,2);

    float b0 = a(2,0)*a(3,1) - a(2,1)*a(3,0);
    float b1 = a(2,0)*a(3,2) - a(2,2)*a(3,0);
    float b2 = a(2,0)*a(3,3) - a(2,3)*a(3,0);
    float b3 = a(2,1)*a(3,2) - a(2,2)*a(3,1);
    float b4 = a(2,1)*a(3,3) - a(2,3)*a(3,1);
    float b5 = a(2,2)*a(3,3) - a(2,3)*a(3,2);

    return a0*b5 - a1*b4 + a2*b3 + a3*b2 - a4*b1 + a5*b0;
}

inline mat4 inverse(const mat4& a) {
    float a0 = a(0,0)*a(1,1) - a(0,1)*a(1,0);
    float a1 = a(0,0)*a(1,2) - a(0,2)*a(1,0);
    float a2 = a(0,0)*a(1,3) - a(0,3)*a(1,0);
    float a3 = a(0,1)*a(1,2) - a(0,2)*a(1,1);
    float a4 = a(0,1)*a(1,3) - a(0,3)*a(1,1);
    float a5 = a(0,2)*a(1,3) - a(0,3)*a(1,2);

    float b0 = a(2,0)*a(3,1) - a(2,1)*a(3,0);
    float b1 = a(2,0)*a(3,2) - a(2,2)*a(3,0);
    float b2 = a(2,0)*a(3,3) - a(2,3)*a(3,0);
    float b3 = a(2,1)*a(3,2) - a(2,2)*a(3,1);
    float b4 = a(2,1)*a(3,3) - a(2,3)*a(3,1);
    float b5 = a(2,2)*a(3,3) - a(2,3)*a(3,2);

    float det = a0*b5 - a1*b4 + a2*b3 + a3*b2 - a4*b1 + a5*b0;
    if (std::fabs(det) <= kEpsilon) return mat4{}; // singular
    float invDet = 1.0f / det;
    mat4 r{};

    r(0,0) = (+ a(1,1)*b5 - a(1,2)*b4 + a(1,3)*b3) * invDet;
    r(0,1) = (- a(0,1)*b5 + a(0,2)*b4 - a(0,3)*b3) * invDet;
    r(0,2) = (+ a(3,1)*a5 - a(3,2)*a4 + a(3,3)*a3) * invDet;
    r(0,3) = (- a(2,1)*a5 + a(2,2)*a4 - a(2,3)*a3) * invDet;

    r(1,0) = (- a(1,0)*b5 + a(1,2)*b2 - a(1,3)*b1) * invDet;
    r(1,1) = (+ a(0,0)*b5 - a(0,2)*b2 + a(0,3)*b1) * invDet;
    r(1,2) = (- a(3,0)*a5 + a(3,2)*a2 - a(3,3)*a1) * invDet;
    r(1,3) = (+ a(2,0)*a5 - a(2,2)*a2 + a(2,3)*a1) * invDet;

    r(2,0) = (+ a(1,0)*b4 - a(1,1)*b2 + a(1,3)*b0) * invDet;
    r(2,1) = (- a(0,0)*b4 + a(0,1)*b2 - a(0,3)*b0) * invDet;
    r(2,2) = (+ a(3,0)*a4 - a(3,1)*a2 + a(3,3)*a0) * invDet;
    r(2,3) = (- a(2,0)*a4 + a(2,1)*a2 - a(2,3)*a0) * invDet;

    r(3,0) = (- a(1,0)*b3 + a(1,1)*b1 - a(1,2)*b0) * invDet;
    r(3,1) = (+ a(0,0)*b3 - a(0,1)*b1 + a(0,2)*b0) * invDet;
    r(3,2) = (- a(3,0)*a3 + a(3,1)*a1 - a(3,2)*a0) * invDet;
    r(3,3) = (+ a(2,0)*a3 - a(2,1)*a1 + a(2,2)*a0) * invDet;

    return r;
}

// ------------- Transform helpers (mat4) -------------
inline mat4 translate(const vec3& t) {
    mat4 r = mat4::identity();
    r(0,3) = t.x; r(1,3) = t.y; r(2,3) = t.z; return r;
}
inline mat4 scale(const vec3& s) {
    mat4 r{}; r(0,0)=s.x; r(1,1)=s.y; r(2,2)=s.z; r(3,3)=1.0f; return r;
}
inline mat4 rotateX(float a) {
    float c = std::cos(a), s = std::sin(a); mat4 r = mat4::identity();
    r(1,1)=c; r(1,2)=-s; r(2,1)=s; r(2,2)=c; return r;
}
inline mat4 rotateY(float a) {
    float c = std::cos(a), s = std::sin(a); mat4 r = mat4::identity();
    r(0,0)=c; r(0,2)=s; r(2,0)=-s; r(2,2)=c; return r;
}
inline mat4 rotateZ(float a) {
    float c = std::cos(a), s = std::sin(a); mat4 r = mat4::identity();
    r(0,0)=c; r(0,1)=-s; r(1,0)=s; r(1,1)=c; return r;
}

inline vec3 transform_point(const mat4& M, const vec3& p) {
    vec4 r = M * vec4(p, 1.0f);
    if (std::fabs(r.w) > kEpsilon) {
        float invw = 1.0f/r.w; return {r.x*invw, r.y*invw, r.z*invw};
    }
    return {r.x, r.y, r.z};
}
inline vec3 transform_dir(const mat4& M, const vec3& d) {
    vec4 r = M * vec4(d, 0.0f); return {r.x, r.y, r.z};
}

inline mat4 TRS(const vec3& t, const vec3& r_eulerXYZ, const vec3& s) {
    return translate(t) * rotateX(r_eulerXYZ.x) * rotateY(r_eulerXYZ.y) * rotateZ(r_eulerXYZ.z) * scale(s);
}

inline mat4 perspective(float fovyRadians, float aspect, float zNear, float zFar) {
    // Right-handed, depth (0..1): camera looks down -Z
    float f = 1.0f / std::tan(fovyRadians * 0.5f);
    mat4 r{};
    r(0, 0) = f / aspect;
    r(1, 1) = f;
    r(2, 2) = (zFar) / (zNear - zFar);
    r(2, 3) = (zFar * zNear) / (zNear - zFar);
    r(3, 2) = -1.0f;
    return r;
}


inline mat4 perspectiveRH(float fovyRadians, float aspect, float zNear, float zFar) {
    // Alias to the RH/OpenGL matrix (for explicitness)
    return perspective(fovyRadians, aspect, zNear, zFar);
}


inline mat4 perspectiveLH(float fovyRadians, float aspect, float zNear, float zFar) {
    // Left-handed, depth (0..1): camera looks down +Z
    // Suits engines that use LH view space and 0..1 NDC Z.
    float f = 1.0f / std::tan(fovyRadians * 0.5f);
    mat4 r{};
    r(0, 0) = f / aspect;
    r(1, 1) = f;
    r(2, 2) = zFar / (zFar - zNear);
    r(2, 3) = (-zNear * zFar) / (zFar - zNear);
    r(3, 2) = 1.0f;
    return r;
}

inline mat4 orthographic(float width, float height, float zNear, float zFar) {
    float fRange = 1.0f / (zNear - zFar);
    mat4 r{}; 
    r(0,0) = 2.0f / width;
    r(1,1) = 2.0f / height;
    r(2,2) = fRange;
	r(2,3) = zNear * fRange;
    r(3,3) = 1.0f;
    return r;
}

inline mat4 orthographic(
    float minX, float maxX,
    float minY, float maxY,
    float zNear, float zFar)
{
    mat4 r{};

    r(0, 0) = 2.0f / (maxX - minX);
    r(0, 3) = -(maxX + minX) / (maxX - minX);

    r(1, 1) = 2.0f / (maxY - minY);
    r(1, 3) = -(maxY + minY) / (maxY - minY);

    // Right-handed, depth 0..1
    // z = -zNear -> 0
    // z = -zFar  -> 1
    r(2, 2) = 1.0f / (zNear - zFar);
    r(2, 3) = zNear / (zNear - zFar);

    r(3, 3) = 1.0f;

    return r;
}

inline mat4 lookAt(const vec3& eye, const vec3& target, const vec3& up) {
    vec3 f = normalize(target - eye);
    vec3 r = normalize(cross(f, up));
    vec3 u = cross(r, f);

    mat4 m = mat4::identity();

    m(0,0) = r.x;
    m(0,1) = r.y;
    m(0,2) = r.z;
    m(0,3) = -dot(r, eye);

    m(1,0) = u.x;
    m(1,1) = u.y;
    m(1,2) = u.z;
    m(1,3) = -dot(u, eye);

    m(2,0) = -f.x;
    m(2,1) = -f.y;
    m(2,2) = -f.z;
    m(2,3) = dot(f, eye);

    return m;
}

// --------------------- quat ---------------------
struct quat {
    // w + xi + yj + zk
    float w, x, y, z;
    constexpr quat() : w(1), x(0), y(0), z(0) {}
    constexpr quat(float w_, float x_, float y_, float z_) : w(w_), x(x_), y(y_), z(z_) {}

    static quat identity() { return quat(); }

    static quat from_axis_angle(const vec3& axis, float angleRadians) {
        vec3 n = normalize(axis);
        float s = std::sin(angleRadians * 0.5f);
        return { std::cos(angleRadians * 0.5f), n.x*s, n.y*s, n.z*s };
    }

    // static quat from_eulerXYZ(const vec3& e) {
    //     // Intrinsic rotations X then Y then Z (roll=pitch=yaw ordering X,Y,Z)
    //     float cx = std::cos(e.x*0.5f), sx = std::sin(e.x*0.5f);
    //     float cy = std::cos(e.y*0.5f), sy = std::sin(e.y*0.5f);
    //     float cz = std::cos(e.z*0.5f), sz = std::sin(e.z*0.5f);
    //     quat qx{cx, sx, 0, 0};
    //     quat qy{cy, 0, sy, 0};
    //     quat qz{cz, 0, 0, sz};
    //     return qz * qy * qx; // Z * Y * X
    // }
};

inline quat operator*(const quat& a, const quat& b) {
    return {
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z,
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w
    };
}

inline quat normalize(const quat& q) {
    float n = std::sqrt(q.w*q.w + q.x*q.x + q.y*q.y + q.z*q.z);
    if (n <= kEpsilon) return quat();
    float inv = 1.0f/n; return {q.w*inv, q.x*inv, q.y*inv, q.z*inv};
}

inline quat slerp(const quat& a, const quat& b, float t) {
    // Based on Shoemake's slerp
    quat q1 = a; quat q2 = b;
    float cosom = q1.w*q2.w + q1.x*q2.x + q1.y*q2.y + q1.z*q2.z;
    if (cosom < 0.0f) { cosom = -cosom; q2 = {-q2.w, -q2.x, -q2.y, -q2.z}; }

    float scale0, scale1;
    if ((1.0f - cosom) > 1e-5f) {
        float omega = std::acos(cosom);
        float sinom = std::sin(omega);
        scale0 = std::sin((1.0f - t)*omega) / sinom;
        scale1 = std::sin(t*omega) / sinom;
    } else {
        // Lerp for very small angles
        scale0 = 1.0f - t; scale1 = t;
    }
    return { scale0*q1.w + scale1*q2.w,
             scale0*q1.x + scale1*q2.x,
             scale0*q1.y + scale1*q2.y,
             scale0*q1.z + scale1*q2.z };
}

inline mat3 to_mat3(const quat& q_) {
    quat q = normalize(q_);
    float xx = q.x*q.x, yy = q.y*q.y, zz = q.z*q.z;
    float xy = q.x*q.y, xz = q.x*q.z, yz = q.y*q.z;
    float wx = q.w*q.x, wy = q.w*q.y, wz = q.w*q.z;

    mat3 r = mat3::identity();
    r(0,0) = 1 - 2*(yy + zz);
    r(1,0) = 2*(xy + wz);
    r(2,0) = 2*(xz - wy);

    r(0,1) = 2*(xy - wz);
    r(1,1) = 1 - 2*(xx + zz);
    r(2,1) = 2*(yz + wx);

    r(0,2) = 2*(xz + wy);
    r(1,2) = 2*(yz - wx);
    r(2,2) = 1 - 2*(xx + yy);
    return r;
}

inline mat4 to_mat4(const quat& q) {
    mat3 R3 = to_mat3(q);
    mat4 R = mat4::identity();
    for (int r=0;r<3;++r) for (int c=0;c<3;++c) R(r,c) = R3(r,c);
    return R;
}

inline quat from_mat3(const mat3& m) {
    // Convert a (assumed orthonormal) 3x3 rotation matrix to a quaternion.
    // This follows the stable algorithm that checks the trace.
    float trace = m(0, 0) + m(1, 1) + m(2, 2);
    if (trace > 0.0f) {
        float s = std::sqrt(trace + 1.0f) * 2.0f; // s = 4*qw
        float qw = 0.25f * s;
        float qx = (m(2, 1) - m(1, 2)) / s;
        float qy = (m(0, 2) - m(2, 0)) / s;
        float qz = (m(1, 0) - m(0, 1)) / s;
        return normalize(quat{ qw, qx, qy, qz });
    }
    else {
        if (m(0, 0) > m(1, 1) && m(0, 0) > m(2, 2)) {
            float s = std::sqrt(1.0f + m(0, 0) - m(1, 1) - m(2, 2)) * 2.0f; // s = 4*qx
            float qw = (m(2, 1) - m(1, 2)) / s;
            float qx = 0.25f * s;
            float qy = (m(0, 1) + m(1, 0)) / s;
            float qz = (m(0, 2) + m(2, 0)) / s;
            return normalize(quat{ qw, qx, qy, qz });
        }
        else if (m(1, 1) > m(2, 2)) {
            float s = std::sqrt(1.0f + m(1, 1) - m(0, 0) - m(2, 2)) * 2.0f; // s = 4*qy
            float qw = (m(0, 2) - m(2, 0)) / s;
            float qx = (m(0, 1) + m(1, 0)) / s;
            float qy = 0.25f * s;
            float qz = (m(1, 2) + m(2, 1)) / s;
            return normalize(quat{ qw, qx, qy, qz });
        }
        else {
            float s = std::sqrt(1.0f + m(2, 2) - m(0, 0) - m(1, 1)) * 2.0f; // s = 4*qz
            float qw = (m(1, 0) - m(0, 1)) / s;
            float qx = (m(0, 2) + m(2, 0)) / s;
            float qy = (m(1, 2) + m(2, 1)) / s;
            float qz = 0.25f * s;
            return normalize(quat{ qw, qx, qy, qz });
        }
    }
}

inline quat from_mat4(const mat4& M) {
    mat3 R = mat3::identity();
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) R(r, c) = M(r, c);
    return from_mat3(R);
}


inline vec3 rotate(const quat& q, const vec3& v) {
    // v' = q * (0,v) * q^{-1}
    quat qn = normalize(q);
    quat p{0, v.x, v.y, v.z};
    quat qi{qn.w, -qn.x, -qn.y, -qn.z};
    quat r = qn * p * qi; return {r.x, r.y, r.z};
}

inline mat4 TRS(const vec3& t, const quat& r, const vec3& s) {
    mat4 M = to_mat4(r);
    M(0,0) *= s.x; M(1,0) *= s.x; M(2,0) *= s.x;
    M(0,1) *= s.y; M(1,1) *= s.y; M(2,1) *= s.y;
    M(0,2) *= s.z; M(1,2) *= s.z; M(2,2) *= s.z;
    M(0,3) = t.x; M(1,3) = t.y; M(2,3) = t.z; M(3,3)=1.0f;
    return M;
}

// --------------------- Handy constructors ---------------------
inline vec3 right() { return {1,0,0}; }
inline vec3 up()    { return {0,1,0}; }
inline vec3 forward(){ return {0,0,-1}; }



struct AABB 
{
    vec3 center;
    vec3 extents;

    AABB() : center(0.0, 0.0, 0.0), extents(FLT_MAX, FLT_MAX, FLT_MAX) {}
    AABB(const vec3& center_, const vec3& extents_) : center(center_), extents(extents_) {}

    static AABB FromMinMax(const vec3& min, const vec3& max) 
    { 
        vec3 center = (max + min) * 0.5f;
        return AABB(center, max - center); 
    }

    vec3 Min() const { return center - extents; }
    vec3 Max() const { return center + extents; }

    bool Intersects(const AABB& b) const 
    {
        vec3 d = abs(center - b.center);

        return d.x <= extents.x + b.extents.x &&
            d.y <= extents.y + b.extents.y &&
            d.z <= extents.z + b.extents.z;
    }

    bool Contains(const AABB& b) const 
    {
        vec3 d = abs(center - b.center);

        return d.x + b.extents.x <= extents.x &&
            d.y + b.extents.y <= extents.y &&
            d.z + b.extents.z <= extents.z;
    }

    //void ExpandToInclude(const AABB& b) {
    //    min.x = std::min(min.x, b.min.x); min.y = std::min(min.y, b.min.y); min.z = std::min(min.z, b.min.z);
    //    max.x = std::max(max.x, b.max.x); max.y = std::max(max.y, b.max.y); max.z = std::max(max.z, b.max.z);
    //}
};



struct Plane 
{
    vec3 normal;
    float d;

    float Distance(const vec3& p) const { return dot(normal, p) + d; }
};


// Conservative AABB-vs-frustum test. Plane normals must point inward.
class Frustum 
{
public:
    enum PlaneIndex { Left = 0, Right, Bottom, Top, Near, Far, Count };

    Frustum() {}
    Frustum(const mat4& vp)
    {
        vec4 r0(vp(0, 0), vp(0, 1), vp(0, 2), vp(0, 3));
        vec4 r1(vp(1, 0), vp(1, 1), vp(1, 2), vp(1, 3));
        vec4 r2(vp(2, 0), vp(2, 1), vp(2, 2), vp(2, 3));
        vec4 r3(vp(3, 0), vp(3, 1), vp(3, 2), vp(3, 3));

        SetPlane(Left, MakePlane(r3 + r0));
        SetPlane(Right, MakePlane(r3 - r0));

        SetPlane(Bottom, MakePlane(r3 + r1));
        SetPlane(Top, MakePlane(r3 - r1));

        SetPlane(Near, MakePlane(r2));
        SetPlane(Far, MakePlane(r3 - r2));

    }

    void SetPlane(PlaneIndex i, const Plane& p) { planes_[i] = p; }

    static Plane MakePlane(const vec4& p)
    {
        vec3 n(p.x, p.y, p.z);
        float len = length(n);
        return {
            n / len,
            p.w / len
        };
    }

    bool Intersects(const AABB& box) const 
    {
        for (int i = 0; i < Count; ++i) 
        {
            const Plane& p = planes_[i];
            float distance = p.Distance(box.center);
            float radius =
                box.extents.x * std::abs(p.normal.x) +
                box.extents.y * std::abs(p.normal.y) +
                box.extents.z * std::abs(p.normal.z);

            if (distance + radius < 0.0f)
                return false;
        }
        return true;
    }

private:
    Plane planes_[Count];
};

}
