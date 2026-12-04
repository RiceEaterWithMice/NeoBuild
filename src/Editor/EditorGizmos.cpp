/**
 * @file EditorGizmos.cpp
 * @brief Applies camera and object transforms through the editor's view and sprite gizmos.
 */
#include "EditorGizmos.h"

#include <ImGuizmo.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>


namespace EditorViewGizmoMath
{
    
    struct Vector3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        constexpr Vector3() = default;
        constexpr Vector3(float xValue, float yValue, float zValue)
            : x(xValue), y(yValue), z(zValue) {}
        explicit Vector3(const float *values)
            : x(values[0]), y(values[1]), z(values[2]) {}

        float &operator[](std::size_t index) noexcept
        {
            return index == 0 ? x : index == 1 ? y : z;
        }

        const float &operator[](std::size_t index) const noexcept
        {
            return index == 0 ? x : index == 1 ? y : z;
        }
    };

    
    struct Vector4
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float w = 0.0f;

        constexpr Vector4() = default;
        constexpr Vector4(float xValue, float yValue, float zValue, float wValue)
            : x(xValue), y(yValue), z(zValue), w(wValue) {}

        float &operator[](std::size_t index) noexcept
        {
            return index == 0 ? x : index == 1 ? y : index == 2 ? z : w;
        }

        const float &operator[](std::size_t index) const noexcept
        {
            return index == 0 ? x : index == 1 ? y : index == 2 ? z : w;
        }
    };

    
    struct Quaternion
    {
        float w = 1.0f;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        constexpr Quaternion() = default;
        constexpr Quaternion(float wValue, float xValue, float yValue, float zValue)
            : w(wValue), x(xValue), y(yValue), z(zValue) {}
    };

    
    struct Matrix4
    {
        float columns[4][4]{};

        constexpr Matrix4(float diagonal)
            : columns{
                { diagonal, 0.0f, 0.0f, 0.0f },
                { 0.0f, diagonal, 0.0f, 0.0f },
                { 0.0f, 0.0f, diagonal, 0.0f },
                { 0.0f, 0.0f, 0.0f, diagonal }
            }
        {
        }

        constexpr Matrix4(float a0, float a1, float a2, float a3,
                          float a4, float a5, float a6, float a7,
                          float a8, float a9, float a10, float a11,
                          float a12, float a13, float a14, float a15)
            : columns{
                { a0, a1, a2, a3 },
                { a4, a5, a6, a7 },
                { a8, a9, a10, a11 },
                { a12, a13, a14, a15 }
            }
        {
        }

        float *operator[](std::size_t column) noexcept { return columns[column]; }
        const float *operator[](std::size_t column) const noexcept { return columns[column]; }
    };

    static constexpr float Pi = 3.14159265358979323846f;

    
    static Vector3 Add(const Vector3 &a, const Vector3 &b) noexcept
    {
        return { a.x + b.x, a.y + b.y, a.z + b.z };
    }

    
    static Vector3 Subtract(const Vector3 &a, const Vector3 &b) noexcept
    {
        return { a.x - b.x, a.y - b.y, a.z - b.z };
    }

    
    static Vector3 Multiply(const Vector3 &v, float scale) noexcept
    {
        return { v.x * scale, v.y * scale, v.z * scale };
    }

    
    static float Dot(const Vector3 &a, const Vector3 &b) noexcept
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    
    static float LengthSquared(const Vector3 &v) noexcept
    {
        return Dot(v, v);
    }

    
    static float Length(const Vector3 &v) noexcept
    {
        return std::sqrt(LengthSquared(v));
    }

    
    static Vector3 Normalize(const Vector3 &v) noexcept
    {
        const float length = Length(v);
        return length > 1.0e-8f ? Multiply(v, 1.0f / length) : Vector3{};
    }

    
    static Vector3 Cross(const Vector3 &a, const Vector3 &b) noexcept
    {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }

    
    static Vector3 Mix(const Vector3 &a, const Vector3 &b, float amount) noexcept
    {
        return Add(Multiply(a, 1.0f - amount), Multiply(b, amount));
    }

    
    static Quaternion Multiply(const Quaternion &a, const Quaternion &b) noexcept
    {
        return {
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
            a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w
        };
    }

    
    static Quaternion Conjugate(const Quaternion &q) noexcept
    {
        return { q.w, -q.x, -q.y, -q.z };
    }

    
    static Vector3 Rotate(const Quaternion &q, const Vector3 &v) noexcept
    {
        const Quaternion point{ 0.0f, v.x, v.y, v.z };
        const Quaternion result = Multiply(Multiply(q, point), Conjugate(q));
        return { result.x, result.y, result.z };
    }

    
    static Quaternion FromBasis(const Vector3 &right, const Vector3 &up,
                                const Vector3 &back) noexcept
    {
        const float m00 = right.x;
        const float m01 = up.x;
        const float m02 = back.x;
        const float m10 = right.y;
        const float m11 = up.y;
        const float m12 = back.y;
        const float m20 = right.z;
        const float m21 = up.z;
        const float m22 = back.z;
        const float trace = m00 + m11 + m22;

        Quaternion result;
        if (trace > 0.0f)
        {
            const float scale = std::sqrt(trace + 1.0f) * 2.0f;
            result.w = 0.25f * scale;
            result.x = (m21 - m12) / scale;
            result.y = (m02 - m20) / scale;
            result.z = (m10 - m01) / scale;
        
        } else if (m00 > m11 && m00 > m22)
        {
            const float scale = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
            result.w = (m21 - m12) / scale;
            result.x = 0.25f * scale;
            result.y = (m01 + m10) / scale;
            result.z = (m02 + m20) / scale;
        
        } else if (m11 > m22)
        {
            const float scale = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
            result.w = (m02 - m20) / scale;
            result.x = (m01 + m10) / scale;
            result.y = 0.25f * scale;
            result.z = (m12 + m21) / scale;
        } else
        {
            const float scale = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
            result.w = (m10 - m01) / scale;
            result.x = (m02 + m20) / scale;
            result.y = (m12 + m21) / scale;
            result.z = 0.25f * scale;
        }
        return result;
    }

    
    static Quaternion LookAt(const Vector3 &direction, const Vector3 &up) noexcept
    {
        const Vector3 forward = Normalize(direction);
        Vector3 right = Normalize(Cross(forward, up));
        if (LengthSquared(right) < 1.0e-8f)
            right = Normalize(Cross(forward, { 0.0f, 0.0f, 1.0f }));
        const Vector3 correctedUp = Normalize(Cross(right, forward));
        return FromBasis(right, correctedUp, Multiply(forward, -1.0f));
    }

    
    static Matrix4 Identity() noexcept
    {
        return Matrix4(1.0f);
    }

    
    static Matrix4 FromQuaternion(const Quaternion &q) noexcept
    {
        const float xx = q.x * q.x;
        const float yy = q.y * q.y;
        const float zz = q.z * q.z;
        const float xy = q.x * q.y;
        const float xz = q.x * q.z;
        const float yz = q.y * q.z;
        const float wx = q.w * q.x;
        const float wy = q.w * q.y;
        const float wz = q.w * q.z;
        
        Matrix4 result(1.0f);
        result[0][0] = 1.0f - 2.0f * (yy + zz);
        result[0][1] = 2.0f * (xy + wz);
        result[0][2] = 2.0f * (xz - wy);
        result[1][0] = 2.0f * (xy - wz);
        result[1][1] = 1.0f - 2.0f * (xx + zz);
        result[1][2] = 2.0f * (yz + wx);
        result[2][0] = 2.0f * (xz + wy);
        result[2][1] = 2.0f * (yz - wx);
        result[2][2] = 1.0f - 2.0f * (xx + yy);
        return result;
    }

    
    static Matrix4 Transpose(const Matrix4 &matrix) noexcept
    {
        
        Matrix4 result(0.0f);
        for (std::size_t column = 0; column < 4; ++column)
            for (std::size_t row = 0; row < 4; ++row)
                result[column][row] = matrix[row][column];
        return result;
    }

    
    static Matrix4 Multiply(const Matrix4 &a, const Matrix4 &b) noexcept
    {
        
        Matrix4 result(0.0f);
        for (std::size_t column = 0; column < 4; ++column)
            for (std::size_t row = 0; row < 4; ++row)
                for (std::size_t index = 0; index < 4; ++index)
                    result[column][row] += a[index][row] * b[column][index];
        return result;
    }

    
    static Vector4 Multiply(const Matrix4 &matrix, const Vector4 &v) noexcept
    {
        const float values[4] = { v.x, v.y, v.z, v.w };
        float result[4]{};
        for (std::size_t row = 0; row < 4; ++row)
            for (std::size_t column = 0; column < 4; ++column)
                result[row] += matrix[column][row] * values[column];
        return { result[0], result[1], result[2], result[3] };
    }

    
    static Vector3 MatrixColumn(const Matrix4 &matrix, int column) noexcept
    {
        return { matrix[column][0], matrix[column][1], matrix[column][2] };
    }

    
    static void SetMatrixColumn(Matrix4 &matrix, int column, const Vector4 &v) noexcept
    {
        matrix[column][0] = v.x;
        matrix[column][1] = v.y;
        matrix[column][2] = v.z;
        matrix[column][3] = v.w;
    }
}


namespace ImViewGuizmo
{
    
    namespace GizmoMath
    {
        
        inline EditorViewGizmoMath::Vector3 make_vec3(float x, float y, float z)
        {
            return { x, y, z };
        }

        
        inline EditorViewGizmoMath::Vector4 make_vec4(float x, float y, float z, float w)
        {
            return { x, y, z, w };
        }

        
        inline EditorViewGizmoMath::Quaternion angleAxis(
            float angle, const EditorViewGizmoMath::Vector3 &axis)
        {
            const EditorViewGizmoMath::Vector3 normal = EditorViewGizmoMath::Normalize(axis);
            const float half = angle * 0.5f;
            const float sine = std::sin(half);
            return { std::cos(half), normal.x * sine, normal.y * sine, normal.z * sine };
        }

        
        inline EditorViewGizmoMath::Quaternion quatLookAt(
            const EditorViewGizmoMath::Vector3 &direction,
            const EditorViewGizmoMath::Vector3 &up)
        {
            return EditorViewGizmoMath::LookAt(direction, up);
        }

        
        inline EditorViewGizmoMath::Matrix4 mat4_identity()
        {
            return EditorViewGizmoMath::Identity();
        }

        
        inline EditorViewGizmoMath::Vector3 cross(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Cross(a, b);
        }

        
        inline float dot(const EditorViewGizmoMath::Vector3 &a,
                         const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Dot(a, b);
        }

        
        inline float dot(const EditorViewGizmoMath::Quaternion &a,
                         const EditorViewGizmoMath::Quaternion &b)
        {
            return a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
        }

        
        inline float length(const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::Length(v);
        }

        
        inline float length2(const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::LengthSquared(v);
        }

        
        inline EditorViewGizmoMath::Vector3 normalize(
            const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::Normalize(v);
        }

        
        inline EditorViewGizmoMath::Vector3 mix(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b, float amount)
        {
            return EditorViewGizmoMath::Mix(a, b, amount);
        }

        
        inline EditorViewGizmoMath::Vector3 add_vv(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Add(a, b);
        }

        
        inline EditorViewGizmoMath::Vector3 subtract_vv(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Subtract(a, b);
        }

        
        inline EditorViewGizmoMath::Vector3 multiply_vf(
            const EditorViewGizmoMath::Vector3 &v, float scale)
        {
            return EditorViewGizmoMath::Multiply(v, scale);
        }

        
        inline EditorViewGizmoMath::Matrix4 mat4_cast(
            const EditorViewGizmoMath::Quaternion &q)
        {
            return EditorViewGizmoMath::FromQuaternion(q);
        }

        
        inline EditorViewGizmoMath::Matrix4 transpose(
            const EditorViewGizmoMath::Matrix4 &matrix)
        {
            return EditorViewGizmoMath::Transpose(matrix);
        }

        
        inline EditorViewGizmoMath::Vector3 get_matrix_col(
            const EditorViewGizmoMath::Matrix4 &matrix, int column)
        {
            return EditorViewGizmoMath::MatrixColumn(matrix, column);
        }

        
        inline void set_matrix_col(EditorViewGizmoMath::Matrix4 &matrix, int column,
                                   const EditorViewGizmoMath::Vector4 &value)
        {
            EditorViewGizmoMath::SetMatrixColumn(matrix, column, value);
        }

        
        inline EditorViewGizmoMath::Quaternion multiply_qq(
            const EditorViewGizmoMath::Quaternion &a,
            const EditorViewGizmoMath::Quaternion &b)
        {
            return EditorViewGizmoMath::Multiply(a, b);
        }

        
        inline EditorViewGizmoMath::Vector3 multiply_qv(
            const EditorViewGizmoMath::Quaternion &q,
            const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::Rotate(q, v);
        }

        
        inline EditorViewGizmoMath::Matrix4 multiply_mm(
            const EditorViewGizmoMath::Matrix4 &a,
            const EditorViewGizmoMath::Matrix4 &b)
        {
            return EditorViewGizmoMath::Multiply(a, b);
        }

        
        inline EditorViewGizmoMath::Vector4 multiply_mv4(
            const EditorViewGizmoMath::Matrix4 &matrix,
            const EditorViewGizmoMath::Vector4 &v)
        {
            return EditorViewGizmoMath::Multiply(matrix, v);
        }
    }
}

#define IMVIEWGUIZMO_VEC3 EditorViewGizmoMath::Vector3
#define IMVIEWGUIZMO_VEC4 EditorViewGizmoMath::Vector4
#define IMVIEWGUIZMO_QUAT EditorViewGizmoMath::Quaternion
#define IMVIEWGUIZMO_MAT4 EditorViewGizmoMath::Matrix4
#define IMVIEWGUIZMO_IMPLEMENTATION
#include <ImViewGuizmo.h>


namespace EditorGizmos
{
    using namespace EditorViewGizmoMath;

    static constexpr double BuildPi = 3.14159265358979323846;
    static constexpr double BuildToGLXY = 1.0 / 1024.0;
    static constexpr double BuildToGLZ = 1.0 / 16384.0;

    
    static Vector3 ToGLPosition(const BuildVector3 &position) noexcept
    {
        return {
            static_cast<float>(position.x * BuildToGLXY),
            static_cast<float>(-position.z * BuildToGLZ),
            static_cast<float>(position.y * BuildToGLXY)
        };
    }

    
    static BuildVector3 FromGLPosition(const Vector3 &position) noexcept
    {
        return {
            static_cast<double>(position.x) / BuildToGLXY,
            static_cast<double>(position.z) / BuildToGLXY,
            -static_cast<double>(position.y) / BuildToGLZ
        };
    }

    
    static Quaternion CameraRotation(const BuildCamera &camera, double aspect) noexcept
    {
        const double yaw = static_cast<double>(camera.angle & 2047) *
            (2.0 * BuildPi / 2048.0);
        const double horizontalFov = std::clamp(camera.fieldOfView, 30.0, 140.0);
        const double tangentVertical = std::tan(horizontalFov * BuildPi / 360.0) /
            std::max(aspect, 0.01);
        const double horizonOffset =
            2.0 * static_cast<double>(std::clamp(camera.horizon, 0, 200)) / 200.0 - 1.0;
        const double pitch = std::atan(horizonOffset * tangentVertical);
        const Vector3 forwardBuild{
            static_cast<float>(std::cos(yaw) * std::cos(pitch)),
            static_cast<float>(std::sin(yaw) * std::cos(pitch)),
            static_cast<float>(-std::sin(pitch))
        };
        const Vector3 upBuild{
            static_cast<float>(-std::cos(yaw) * std::sin(pitch)),
            static_cast<float>(-std::sin(yaw) * std::sin(pitch)),
            static_cast<float>(-std::cos(pitch))
        };
        const Vector3 forwardGL{ forwardBuild.x, -forwardBuild.z, forwardBuild.y };
        const Vector3 upGL{ upBuild.x, -upBuild.z, upBuild.y };
        return LookAt(forwardGL, upGL);
    }

    
    static void ApplyCameraRotation(BuildCamera &camera, const Vector3 &positionGL,
                                    const Quaternion &rotation, double aspect) noexcept
    {
        camera.position = FromGLPosition(positionGL);
        const Vector3 forwardGL = Rotate(rotation, { 0.0f, 0.0f, -1.0f });
        const Vector3 forwardBuild{ forwardGL.x, forwardGL.z, -forwardGL.y };
        const double yaw = std::atan2(forwardBuild.y, forwardBuild.x);
        const double pitch = std::asin(std::clamp(-static_cast<double>(forwardBuild.z), -1.0, 1.0));
        camera.angle = static_cast<std::int32_t>(std::lround(
            yaw * 2048.0 / (2.0 * BuildPi))) & 2047;
        const double horizontalFov = std::clamp(camera.fieldOfView, 30.0, 140.0);
        const double tangentVertical = std::tan(horizontalFov * BuildPi / 360.0) /
            std::max(aspect, 0.01);
        const double horizonOffset = std::tan(pitch) / tangentVertical;
        camera.horizon = std::clamp(static_cast<std::int32_t>(std::lround(
            (horizonOffset + 1.0) * 100.0)), 0, 200);
    }

    
    static void MakeViewProjection(const BuildCamera &camera, double aspect,
                                   float *view, float *projection)
    {
        std::fill_n(view, 16, 0.0f);
        std::fill_n(projection, 16, 0.0f);
        const double yaw = (90.0 + static_cast<double>(camera.angle & 2047) *
            (360.0 / 2048.0)) * BuildPi / 180.0;
        const double cosine = std::cos(yaw);
        const double sine = std::sin(yaw);
        const Vector3 position = ToGLPosition(camera.position);
        view[0] = static_cast<float>(cosine);
        view[2] = static_cast<float>(-sine);
        view[5] = 1.0f;
        view[8] = static_cast<float>(sine);
        view[10] = static_cast<float>(cosine);
        view[12] = static_cast<float>(-(cosine * position.x + sine * position.z));
        view[13] = -position.y;
        view[14] = static_cast<float>(sine * position.x - cosine * position.z);
        view[15] = 1.0f;

        const double horizontalFov = std::clamp(camera.fieldOfView, 30.0, 140.0);
        const double verticalFov = 2.0 * std::atan(
            std::tan(horizontalFov * BuildPi / 360.0) / std::max(aspect, 0.01));
        const double nearPlane = std::clamp(camera.nearClipPlane, 0.001, 1000.0);
        const double farPlane = std::clamp(camera.farClipPlane, nearPlane + 1.0, 10000000.0);
        const double halfHeight = std::tan(verticalFov * 0.5) * nearPlane;
        const double halfWidth = halfHeight * aspect;
        const double horizon = static_cast<double>(std::clamp(camera.horizon, 0, 200)) / 200.0;
        const double top = halfHeight * 2.0 * horizon;
        const double bottom = top - halfHeight * 2.0;
        projection[0] = static_cast<float>((2.0 * nearPlane) / (2.0 * halfWidth));
        projection[5] = static_cast<float>((2.0 * nearPlane) / (top - bottom));
        projection[9] = static_cast<float>((top + bottom) / (top - bottom));
        projection[10] = static_cast<float>(-(farPlane + nearPlane) / (farPlane - nearPlane));
        projection[11] = -1.0f;
        projection[14] = static_cast<float>(-(2.0 * farPlane * nearPlane) /
            (farPlane - nearPlane));
    }

    
    static void MakeSpriteMatrix(const BuildWorld &world, const BuildCamera &camera,
                                 const BuildSprite &sprite, float *matrix) noexcept
    {
        std::fill_n(matrix, 16, 0.0f);
        const Vector3 position = ToGLPosition(sprite.position);
        const int alignment = sprite.flags & 48;
        double angle = 0.0;
        if (alignment == 32 || sprite.voxelAsset >= 0)
            angle = -static_cast<double>(sprite.angle & 2047) *
                (2.0 * BuildPi / 2048.0);
        
        else if (alignment == 16)
            angle = -static_cast<double>(sprite.angle & 2047) *
                (2.0 * BuildPi / 2048.0) - BuildPi * 0.5;
        else
            angle = -static_cast<double>(camera.angle & 2047) *
                (2.0 * BuildPi / 2048.0) - BuildPi * 0.5;

        const float cosine = static_cast<float>(std::cos(angle));
        const float sine = static_cast<float>(std::sin(angle));
        float halfWidth = static_cast<float>(std::max(1.0, sprite.xRepeat / 64.0));
        float halfHeight = static_cast<float>(std::max(1.0, sprite.yRepeat / 64.0));
        if (sprite.texture >= 0 && static_cast<std::size_t>(sprite.texture) < world.tiles.size())
        {
            const BuildTile &tile = world.tiles[static_cast<std::size_t>(sprite.texture)];
            if (tile.width > 0 && tile.height > 0)
            {
                halfWidth = static_cast<float>(tile.width) * sprite.xRepeat / 8192.0f;
                halfHeight = static_cast<float>(tile.height) * sprite.yRepeat / 8192.0f;
            }
        }
        const float voxelScale = static_cast<float>(std::max(0.01, sprite.voxelScale / 32.0));
        const float scaleX = sprite.voxelAsset >= 0 ? voxelScale : halfWidth;
        const float scaleY = alignment == 32 ? 1.0f :
            (sprite.voxelAsset >= 0 ? voxelScale : halfHeight);
        const float scaleZ = alignment == 32 ? halfHeight :
            (sprite.voxelAsset >= 0 ? voxelScale : 1.0f);

        matrix[0] = cosine * scaleX;
        matrix[2] = -sine * scaleX;
        matrix[5] = scaleY;
        matrix[8] = sine * scaleZ;
        matrix[10] = cosine * scaleZ;
        matrix[12] = position.x;
        matrix[13] = position.y;
        matrix[14] = position.z;
        matrix[15] = 1.0f;
    }

    
    static void ApplySpriteMatrix(const BuildWorld &world, BuildSprite &sprite,
                                  const float *matrix) noexcept
    {
        const BuildVector3 position{
            static_cast<double>(matrix[12]) / BuildToGLXY,
            static_cast<double>(matrix[14]) / BuildToGLXY,
            -static_cast<double>(matrix[13]) / BuildToGLZ
        };
        sprite.position = position;

        const int alignment = sprite.flags & 48;
        if (alignment == 32 || alignment == 16 || sprite.voxelAsset >= 0)
        {
            const double angle = alignment == 16
                ? std::atan2(static_cast<double>(matrix[2]), static_cast<double>(matrix[0])) -
                    BuildPi * 0.5
                : std::atan2(static_cast<double>(matrix[2]), static_cast<double>(matrix[0]));
            const double buildAngle = alignment == 16 ? angle : angle;
            sprite.angle = static_cast<std::int16_t>(static_cast<std::int32_t>(std::lround(
                buildAngle * 2048.0 / (2.0 * BuildPi))) & 2047);
        }

        const auto columnLength = [matrix](int column)
        {
            const std::size_t start = static_cast<std::size_t>(column) * 4u;
            return std::sqrt(matrix[start] * matrix[start] +
                matrix[start + 1u] * matrix[start + 1u] +
                matrix[start + 2u] * matrix[start + 2u]);
        };
        const float scaleX = std::max(1.0f / 32.0f, columnLength(0));
        const float scaleY = std::max(1.0f / 32.0f, columnLength(1));
        const float scaleZ = std::max(1.0f / 32.0f, columnLength(2));
        if (sprite.voxelAsset >= 0)
            sprite.voxelScale = static_cast<double>((scaleX + scaleY + scaleZ) / 3.0f) * 32.0;
        else
        {
            std::uint32_t tileWidth = 64;
            std::uint32_t tileHeight = 64;
            if (sprite.texture >= 0 &&
                static_cast<std::size_t>(sprite.texture) < world.tiles.size())
            {
                const BuildTile &tile = world.tiles[static_cast<std::size_t>(sprite.texture)];
                if (tile.width > 0 && tile.height > 0)
                {
                    tileWidth = tile.width;
                    tileHeight = tile.height;
                }
            }
            sprite.xRepeat = static_cast<std::uint8_t>(std::clamp(
                std::lround(scaleX * 8192.0f / static_cast<float>(tileWidth)), 1l, 255l));
            const float heightScale = alignment == 32 ? scaleZ : scaleY;
            sprite.yRepeat = static_cast<std::uint8_t>(std::clamp(
                std::lround(heightScale * 8192.0f / static_cast<float>(tileHeight)), 1l, 255l));
        }
    }
}

void EditorGizmos::BeginFrame()
{
    ImViewGuizmo::BeginFrame();
    ImGuizmo::BeginFrame();
}

bool EditorGizmos::DrawView(BuildCamera &camera, ImVec2 origin, ImVec2 size)
{
    if (size.x <= 0.0f || size.y <= 0.0f) return false;
    const double aspect = static_cast<double>(size.x) / size.y;
    ImViewGuizmo::Style &style = ImViewGuizmo::GetStyle();
    style.scale = 0.48f;
    style.animateSnap = true;
    style.snapAnimationDuration = 0.25f;

    Vector3 cameraPosition = ToGLPosition(camera.position);
    Quaternion rotation = CameraRotation(camera, aspect);
    const Vector3 forward = Rotate(rotation, { 0.0f, 0.0f, -1.0f });
    const Vector3 pivot = Add(cameraPosition, Multiply(forward, 4.0f));
    const Vector3 originalPosition = cameraPosition;
    const Quaternion originalRotation = rotation;

    
    const ImVec2 rotatePosition(origin.x + size.x - 76.0f, origin.y + 76.0f);
    
    const ImVec2 dollyPosition(origin.x + size.x - 58.0f, origin.y + 154.0f);
    
    const ImVec2 panPosition(origin.x + size.x - 58.0f, origin.y + 212.0f);
    const bool rotated = ImViewGuizmo::Rotate(cameraPosition, rotation, pivot, rotatePosition);
    const bool dolly = ImViewGuizmo::Dolly(cameraPosition, rotation, dollyPosition);
    const bool panned = ImViewGuizmo::Pan(cameraPosition, rotation, panPosition);
    const bool changed = rotated || dolly || panned ||
        
        LengthSquared(Subtract(cameraPosition, originalPosition)) > 1.0e-10f ||
        std::fabs(ImViewGuizmo::GizmoMath::dot(rotation, originalRotation) - 1.0f) > 1.0e-7f;
    if (changed)
        
        ApplyCameraRotation(camera, cameraPosition, rotation, aspect);
    return changed;
}

bool EditorGizmos::DrawSprite(const BuildWorld &world, const BuildCamera &camera,
                              BuildSprite &sprite, ImVec2 origin, ImVec2 size,
                              Operation operation)
{
    if (size.x <= 0.0f || size.y <= 0.0f) return false;

    float view[16]{};
    float projection[16]{};
    float model[16]{};
    const double aspect = static_cast<double>(size.x) / size.y;
    
    MakeViewProjection(camera, aspect, view, projection);
    
    MakeSpriteMatrix(world, camera, sprite, model);

    ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
    ImGuizmo::SetRect(origin.x, origin.y, size.x, size.y);
    ImGuizmo::SetOrthographic(false);

    ImGuizmo::OPERATION gizmoOperation = ImGuizmo::TRANSLATE;
    if (operation == Operation::Rotate) gizmoOperation = ImGuizmo::ROTATE_Y;
    
    else if (operation == Operation::Scale) gizmoOperation = ImGuizmo::SCALE;
    const ImGuizmo::MODE gizmoMode = operation == Operation::Translate
        ? ImGuizmo::WORLD : ImGuizmo::LOCAL;
    const bool changed = ImGuizmo::Manipulate(
        view, projection, gizmoOperation, gizmoMode, model);
    if (changed) ApplySpriteMatrix(world, sprite, model);
    return changed;
}

bool EditorGizmos::IsViewUsing() noexcept
{
    return ImViewGuizmo::IsUsing();
}

bool EditorGizmos::IsViewOver() noexcept
{
    return ImViewGuizmo::IsOver();
}

bool EditorGizmos::IsSpriteUsing() noexcept
{
    return ImGuizmo::IsUsing();
}

bool EditorGizmos::IsSpriteOver() noexcept
{
    return ImGuizmo::IsOver();
}
