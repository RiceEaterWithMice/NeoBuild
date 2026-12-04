/**
 * @file EditorGizmos.cpp
 * @brief Draws the camera and object transform gizmos used by the map editor.
 */
#include "EditorGizmos.h"

#include <ImGuizmo.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

/**
 * @brief Groups the editor view gizmo math helpers used by this file.
 */
namespace EditorViewGizmoMath
{
    /**
     * @brief Stores or manages the vector3 data used by this part of the project.
     */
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

    /**
     * @brief Stores or manages the vector4 data used by this part of the project.
     */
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

    /**
     * @brief Stores or manages the quaternion data used by this part of the project.
     */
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

    /**
     * @brief Stores or manages the matrix4 data used by this part of the project.
     */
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

    /**
     * @brief Handles add for this part of NeoBuild.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @return The add value.
     */
    static Vector3 Add(const Vector3 &a, const Vector3 &b) noexcept
    {
        return { a.x + b.x, a.y + b.y, a.z + b.z };
    }

    /**
     * @brief Handles subtract for this part of NeoBuild.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @return The subtract value.
     */
    static Vector3 Subtract(const Vector3 &a, const Vector3 &b) noexcept
    {
        return { a.x - b.x, a.y - b.y, a.z - b.z };
    }

    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param v The v value used by this operation.
     * @param scale The scale value used by this operation.
     * @return The multiply value.
     */
    static Vector3 Multiply(const Vector3 &v, float scale) noexcept
    {
        return { v.x * scale, v.y * scale, v.z * scale };
    }

    /**
     * @brief Handles dot for this part of NeoBuild.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @return The dot value.
     */
    static float Dot(const Vector3 &a, const Vector3 &b) noexcept
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    /**
     * @brief Handles length squared for this part of NeoBuild.
     * @param v The v value used by this operation.
     * @return The length squared value.
     */
    static float LengthSquared(const Vector3 &v) noexcept
    {
        return Dot(v, v);
    }

    /**
     * @brief Handles length for this part of NeoBuild.
     * @param v The v value used by this operation.
     * @return The length value.
     */
    static float Length(const Vector3 &v) noexcept
    {
        return std::sqrt(LengthSquared(v));
    }

    /**
     * @brief Handles normalize for this part of NeoBuild.
     * @param v The v value used by this operation.
     * @return The normalize value.
     */
    static Vector3 Normalize(const Vector3 &v) noexcept
    {
        const float length = Length(v);
        return length > 1.0e-8f ? Multiply(v, 1.0f / length) : Vector3{};
    }

    /**
     * @brief Handles cross for this part of NeoBuild.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @return The cross value.
     */
    static Vector3 Cross(const Vector3 &a, const Vector3 &b) noexcept
    {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }

    /**
     * @brief Handles mix for this part of NeoBuild.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @param amount The amount value used by this operation.
     * @return The mix value.
     */
    static Vector3 Mix(const Vector3 &a, const Vector3 &b, float amount) noexcept
    {
        return Add(Multiply(a, 1.0f - amount), Multiply(b, amount));
    }

    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @return The multiply value.
     */
    static Quaternion Multiply(const Quaternion &a, const Quaternion &b) noexcept
    {
        return {
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
            a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w
        };
    }

    /**
     * @brief Handles conjugate for this part of NeoBuild.
     * @param q The q value used by this operation.
     * @return The conjugate value.
     */
    static Quaternion Conjugate(const Quaternion &q) noexcept
    {
        return { q.w, -q.x, -q.y, -q.z };
    }

    /**
     * @brief Handles rotate for this part of NeoBuild.
     * @param q The q value used by this operation.
     * @param v The v value used by this operation.
     * @return The rotate value.
     */
    static Vector3 Rotate(const Quaternion &q, const Vector3 &v) noexcept
    {
        const Quaternion point{ 0.0f, v.x, v.y, v.z };
        const Quaternion result = Multiply(Multiply(q, point), Conjugate(q));
        return { result.x, result.y, result.z };
    }

    /**
     * @brief Handles from basis for this part of NeoBuild.
     * @param right The right value used by this operation.
     * @param up The up value used by this operation.
     * @param back The back value used by this operation.
     * @return The from basis value.
     */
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
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param m22 The m22 value used by this operation.
         * @return The if value.
         */
        } else if (m00 > m11 && m00 > m22)
        {
            const float scale = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
            result.w = (m21 - m12) / scale;
            result.x = 0.25f * scale;
            result.y = (m01 + m10) / scale;
            result.z = (m02 + m20) / scale;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param m22 The m22 value used by this operation.
         * @return The if value.
         */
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

    /**
     * @brief Handles look at for this part of NeoBuild.
     * @param direction The direction value used by this operation.
     * @param up The up value used by this operation.
     * @return The look at value.
     */
    static Quaternion LookAt(const Vector3 &direction, const Vector3 &up) noexcept
    {
        const Vector3 forward = Normalize(direction);
        Vector3 right = Normalize(Cross(forward, up));
        if (LengthSquared(right) < 1.0e-8f)
            right = Normalize(Cross(forward, { 0.0f, 0.0f, 1.0f }));
        const Vector3 correctedUp = Normalize(Cross(right, forward));
        return FromBasis(right, correctedUp, Multiply(forward, -1.0f));
    }

    /**
     * @brief Handles identity for this part of NeoBuild.
     * @return The identity value.
     */
    static Matrix4 Identity() noexcept
    {
        return Matrix4(1.0f);
    }

    /**
     * @brief Handles from quaternion for this part of NeoBuild.
     * @param q The q value used by this operation.
     * @return The from quaternion value.
     */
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
        /**
         * @brief Handles result for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @return The result value.
         */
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

    /**
     * @brief Handles transpose for this part of NeoBuild.
     * @param matrix The matrix value used by this operation.
     * @return The transpose value.
     */
    static Matrix4 Transpose(const Matrix4 &matrix) noexcept
    {
        /**
         * @brief Handles result for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @return The result value.
         */
        Matrix4 result(0.0f);
        for (std::size_t column = 0; column < 4; ++column)
            for (std::size_t row = 0; row < 4; ++row)
                result[column][row] = matrix[row][column];
        return result;
    }

    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @return The multiply value.
     */
    static Matrix4 Multiply(const Matrix4 &a, const Matrix4 &b) noexcept
    {
        /**
         * @brief Handles result for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @return The result value.
         */
        Matrix4 result(0.0f);
        for (std::size_t column = 0; column < 4; ++column)
            for (std::size_t row = 0; row < 4; ++row)
                for (std::size_t index = 0; index < 4; ++index)
                    result[column][row] += a[index][row] * b[column][index];
        return result;
    }

    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param matrix The matrix value used by this operation.
     * @param v The v value used by this operation.
     * @return The multiply value.
     */
    static Vector4 Multiply(const Matrix4 &matrix, const Vector4 &v) noexcept
    {
        const float values[4] = { v.x, v.y, v.z, v.w };
        float result[4]{};
        for (std::size_t row = 0; row < 4; ++row)
            for (std::size_t column = 0; column < 4; ++column)
                result[row] += matrix[column][row] * values[column];
        return { result[0], result[1], result[2], result[3] };
    }

    /**
     * @brief Handles matrix column for this part of NeoBuild.
     * @param matrix The matrix value used by this operation.
     * @param column The column value used by this operation.
     * @return The matrix column value.
     */
    static Vector3 MatrixColumn(const Matrix4 &matrix, int column) noexcept
    {
        return { matrix[column][0], matrix[column][1], matrix[column][2] };
    }

    /**
     * @brief Sets the matrix column to the value supplied by the caller.
     * @param matrix The matrix value used by this operation.
     * @param column The column value used by this operation.
     * @param v The v value used by this operation.
     */
    static void SetMatrixColumn(Matrix4 &matrix, int column, const Vector4 &v) noexcept
    {
        matrix[column][0] = v.x;
        matrix[column][1] = v.y;
        matrix[column][2] = v.z;
        matrix[column][3] = v.w;
    }
}

/**
 * @brief Groups the im view guizmo helpers used by this file.
 */
namespace ImViewGuizmo
{
    /**
     * @brief Groups the gizmo math helpers used by this file.
     */
    namespace GizmoMath
    {
        /**
         * @brief Handles make_vec3 for this part of NeoBuild.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param z The z value used by this operation.
         * @return The make_vec3 value.
         */
        inline EditorViewGizmoMath::Vector3 make_vec3(float x, float y, float z)
        {
            return { x, y, z };
        }

        /**
         * @brief Handles make_vec4 for this part of NeoBuild.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param z The z value used by this operation.
         * @param w The w value used by this operation.
         * @return The make_vec4 value.
         */
        inline EditorViewGizmoMath::Vector4 make_vec4(float x, float y, float z, float w)
        {
            return { x, y, z, w };
        }

        /**
         * @brief Handles angle axis for this part of NeoBuild.
         * @param angle The angle value used by this operation.
         * @param axis The axis value used by this operation.
         * @return The angle axis value.
         */
        inline EditorViewGizmoMath::Quaternion angleAxis(
            float angle, const EditorViewGizmoMath::Vector3 &axis)
        {
            const EditorViewGizmoMath::Vector3 normal = EditorViewGizmoMath::Normalize(axis);
            const float half = angle * 0.5f;
            const float sine = std::sin(half);
            return { std::cos(half), normal.x * sine, normal.y * sine, normal.z * sine };
        }

        /**
         * @brief Handles quat look at for this part of NeoBuild.
         * @param direction The direction value used by this operation.
         * @param up The up value used by this operation.
         * @return The quat look at value.
         */
        inline EditorViewGizmoMath::Quaternion quatLookAt(
            const EditorViewGizmoMath::Vector3 &direction,
            const EditorViewGizmoMath::Vector3 &up)
        {
            return EditorViewGizmoMath::LookAt(direction, up);
        }

        /**
         * @brief Handles mat4_identity for this part of NeoBuild.
         * @return The mat4_identity value.
         */
        inline EditorViewGizmoMath::Matrix4 mat4_identity()
        {
            return EditorViewGizmoMath::Identity();
        }

        /**
         * @brief Handles cross for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @return The cross value.
         */
        inline EditorViewGizmoMath::Vector3 cross(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Cross(a, b);
        }

        /**
         * @brief Handles dot for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @return The dot value.
         */
        inline float dot(const EditorViewGizmoMath::Vector3 &a,
                         const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Dot(a, b);
        }

        /**
         * @brief Handles dot for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @return The dot value.
         */
        inline float dot(const EditorViewGizmoMath::Quaternion &a,
                         const EditorViewGizmoMath::Quaternion &b)
        {
            return a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
        }

        /**
         * @brief Handles length for this part of NeoBuild.
         * @param v The v value used by this operation.
         * @return The length value.
         */
        inline float length(const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::Length(v);
        }

        /**
         * @brief Handles length2 for this part of NeoBuild.
         * @param v The v value used by this operation.
         * @return The length2 value.
         */
        inline float length2(const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::LengthSquared(v);
        }

        /**
         * @brief Handles normalize for this part of NeoBuild.
         * @param v The v value used by this operation.
         * @return The normalize value.
         */
        inline EditorViewGizmoMath::Vector3 normalize(
            const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::Normalize(v);
        }

        /**
         * @brief Handles mix for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @param amount The amount value used by this operation.
         * @return The mix value.
         */
        inline EditorViewGizmoMath::Vector3 mix(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b, float amount)
        {
            return EditorViewGizmoMath::Mix(a, b, amount);
        }

        /**
         * @brief Handles add_vv for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @return The add_vv value.
         */
        inline EditorViewGizmoMath::Vector3 add_vv(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Add(a, b);
        }

        /**
         * @brief Handles subtract_vv for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @return The subtract_vv value.
         */
        inline EditorViewGizmoMath::Vector3 subtract_vv(
            const EditorViewGizmoMath::Vector3 &a,
            const EditorViewGizmoMath::Vector3 &b)
        {
            return EditorViewGizmoMath::Subtract(a, b);
        }

        /**
         * @brief Handles multiply_vf for this part of NeoBuild.
         * @param v The v value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The multiply_vf value.
         */
        inline EditorViewGizmoMath::Vector3 multiply_vf(
            const EditorViewGizmoMath::Vector3 &v, float scale)
        {
            return EditorViewGizmoMath::Multiply(v, scale);
        }

        /**
         * @brief Handles mat4_cast for this part of NeoBuild.
         * @param q The q value used by this operation.
         * @return The mat4_cast value.
         */
        inline EditorViewGizmoMath::Matrix4 mat4_cast(
            const EditorViewGizmoMath::Quaternion &q)
        {
            return EditorViewGizmoMath::FromQuaternion(q);
        }

        /**
         * @brief Handles transpose for this part of NeoBuild.
         * @param matrix The matrix value used by this operation.
         * @return The transpose value.
         */
        inline EditorViewGizmoMath::Matrix4 transpose(
            const EditorViewGizmoMath::Matrix4 &matrix)
        {
            return EditorViewGizmoMath::Transpose(matrix);
        }

        /**
         * @brief Handles get_matrix_col for this part of NeoBuild.
         * @param matrix The matrix value used by this operation.
         * @param column The column value used by this operation.
         * @return The get_matrix_col value.
         */
        inline EditorViewGizmoMath::Vector3 get_matrix_col(
            const EditorViewGizmoMath::Matrix4 &matrix, int column)
        {
            return EditorViewGizmoMath::MatrixColumn(matrix, column);
        }

        /**
         * @brief Handles set_matrix_col for this part of NeoBuild.
         * @param matrix The matrix value used by this operation.
         * @param column The column value used by this operation.
         * @param value Value to set or check.
         */
        inline void set_matrix_col(EditorViewGizmoMath::Matrix4 &matrix, int column,
                                   const EditorViewGizmoMath::Vector4 &value)
        {
            EditorViewGizmoMath::SetMatrixColumn(matrix, column, value);
        }

        /**
         * @brief Handles multiply_qq for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @return The multiply_qq value.
         */
        inline EditorViewGizmoMath::Quaternion multiply_qq(
            const EditorViewGizmoMath::Quaternion &a,
            const EditorViewGizmoMath::Quaternion &b)
        {
            return EditorViewGizmoMath::Multiply(a, b);
        }

        /**
         * @brief Handles multiply_qv for this part of NeoBuild.
         * @param q The q value used by this operation.
         * @param v The v value used by this operation.
         * @return The multiply_qv value.
         */
        inline EditorViewGizmoMath::Vector3 multiply_qv(
            const EditorViewGizmoMath::Quaternion &q,
            const EditorViewGizmoMath::Vector3 &v)
        {
            return EditorViewGizmoMath::Rotate(q, v);
        }

        /**
         * @brief Handles multiply_mm for this part of NeoBuild.
         * @param a The a value used by this operation.
         * @param b The b value used by this operation.
         * @return The multiply_mm value.
         */
        inline EditorViewGizmoMath::Matrix4 multiply_mm(
            const EditorViewGizmoMath::Matrix4 &a,
            const EditorViewGizmoMath::Matrix4 &b)
        {
            return EditorViewGizmoMath::Multiply(a, b);
        }

        /**
         * @brief Handles multiply_mv4 for this part of NeoBuild.
         * @param matrix The matrix value used by this operation.
         * @param v The v value used by this operation.
         * @return The multiply_mv4 value.
         */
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

/**
 * @brief Groups the editor gizmos helpers used by this file.
 */
namespace EditorGizmos
{
    using namespace EditorViewGizmoMath;

    static constexpr double BuildPi = 3.14159265358979323846;
    static constexpr double BuildToGLXY = 1.0 / 1024.0;
    static constexpr double BuildToGLZ = 1.0 / 16384.0;

    /**
     * @brief Handles to gl position for this part of NeoBuild.
     * @param position The position value used by this operation.
     * @return The to gl position value.
     */
    static Vector3 ToGLPosition(const BuildVector3 &position) noexcept
    {
        return {
            static_cast<float>(position.x * BuildToGLXY),
            static_cast<float>(-position.z * BuildToGLZ),
            static_cast<float>(position.y * BuildToGLXY)
        };
    }

    /**
     * @brief Handles from gl position for this part of NeoBuild.
     * @param position The position value used by this operation.
     * @return The from gl position value.
     */
    static BuildVector3 FromGLPosition(const Vector3 &position) noexcept
    {
        return {
            static_cast<double>(position.x) / BuildToGLXY,
            static_cast<double>(position.z) / BuildToGLXY,
            -static_cast<double>(position.y) / BuildToGLZ
        };
    }

    /**
     * @brief Handles camera rotation for this part of NeoBuild.
     * @param camera Camera state to read or update.
     * @param aspect The aspect value used by this operation.
     * @return The camera rotation value.
     */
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

    /**
     * @brief Applies camera rotation to the current object or world.
     * @param camera Camera state to read or update.
     * @param positionGL The position gl value used by this operation.
     * @param rotation The rotation value used by this operation.
     * @param aspect The aspect value used by this operation.
     */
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

    /**
     * @brief Handles make view projection for this part of NeoBuild.
     * @param camera Camera state to read or update.
     * @param aspect The aspect value used by this operation.
     * @param view The view value used by this operation.
     * @param projection The projection value used by this operation.
     */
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

    /**
     * @brief Handles make sprite matrix for this part of NeoBuild.
     * @param world Map and world data used by this operation.
     * @param camera Camera state to read or update.
     * @param sprite The sprite value used by this operation.
     * @param matrix The matrix value used by this operation.
     */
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
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param alignment The alignment value used by this operation.
         * @return The if value.
         */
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

    /**
     * @brief Applies sprite matrix to the current object or world.
     * @param world Map and world data used by this operation.
     * @param sprite The sprite value used by this operation.
     * @param matrix The matrix value used by this operation.
     */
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

    /**
     * @brief Handles rotate position for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The rotate position value.
     */
    const ImVec2 rotatePosition(origin.x + size.x - 76.0f, origin.y + 76.0f);
    /**
     * @brief Handles dolly position for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The dolly position value.
     */
    const ImVec2 dollyPosition(origin.x + size.x - 58.0f, origin.y + 154.0f);
    /**
     * @brief Handles pan position for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The pan position value.
     */
    const ImVec2 panPosition(origin.x + size.x - 58.0f, origin.y + 212.0f);
    const bool rotated = ImViewGuizmo::Rotate(cameraPosition, rotation, pivot, rotatePosition);
    const bool dolly = ImViewGuizmo::Dolly(cameraPosition, rotation, dollyPosition);
    const bool panned = ImViewGuizmo::Pan(cameraPosition, rotation, panPosition);
    const bool changed = rotated || dolly || panned ||
        /**
         * @brief Handles length squared for this part of NeoBuild.
         * @return The length squared value.
         */
        LengthSquared(Subtract(cameraPosition, originalPosition)) > 1.0e-10f ||
        std::fabs(ImViewGuizmo::GizmoMath::dot(rotation, originalRotation) - 1.0f) > 1.0e-7f;
    if (changed)
        /**
         * @brief Applies camera rotation to the current object or world.
         * @param camera Camera state to read or update.
         * @param cameraPosition The camera position value used by this operation.
         * @param rotation The rotation value used by this operation.
         * @param aspect The aspect value used by this operation.
         * @return The apply camera rotation value.
         */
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
    /**
     * @brief Handles make view projection for this part of NeoBuild.
     * @param camera Camera state to read or update.
     * @param aspect The aspect value used by this operation.
     * @param view The view value used by this operation.
     * @param projection The projection value used by this operation.
     * @return The make view projection value.
     */
    MakeViewProjection(camera, aspect, view, projection);
    /**
     * @brief Handles make sprite matrix for this part of NeoBuild.
     * @param world Map and world data used by this operation.
     * @param camera Camera state to read or update.
     * @param sprite The sprite value used by this operation.
     * @param model The model value used by this operation.
     * @return The make sprite matrix value.
     */
    MakeSpriteMatrix(world, camera, sprite, model);

    ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
    ImGuizmo::SetRect(origin.x, origin.y, size.x, size.y);
    ImGuizmo::SetOrthographic(false);

    ImGuizmo::OPERATION gizmoOperation = ImGuizmo::TRANSLATE;
    if (operation == Operation::Rotate) gizmoOperation = ImGuizmo::ROTATE_Y;
    /**
     * @brief Handles if for this part of NeoBuild.
     * @param operation The operation value used by this operation.
     * @return The if value.
     */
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
