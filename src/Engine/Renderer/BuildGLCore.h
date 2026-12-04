/**
 * @file BuildGLCore.h
 * @brief Loads the OpenGL entry points and keeps track of renderer state.
 */
#pragma once

#include <glad/gl.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Legacy enumerants the OpenGL core profile no longer defines. The renderer
// keeps its fixed-function vocabulary, and BuildGLCore interprets these values
// instead of sending them to the driver.
constexpr GLenum BGL_ALPHA_TEST = 0x0BC0;
constexpr GLenum BGL_CLIP_PLANE0 = 0x3000;
constexpr GLenum BGL_MODELVIEW = 0x1700;
constexpr GLenum BGL_PROJECTION = 0x1701;
constexpr GLenum BGL_MODELVIEW_MATRIX = 0x0BA6;
constexpr GLenum BGL_PROJECTION_MATRIX = 0x0BA7;

// Minimal OpenGL 3.3 core back end for the renderer. It loads the GL entry
// points, owns one shader, and emulates the small part of immediate mode the
// renderer needs: current color/texture coordinate, matrix stacks, alpha test
// and one clip plane. Vertices are collected in a CPU batch and drawn with one
// glDrawArrays call whenever any state that affects drawing changes, so runs of
// quads that share a texture and state become a single draw call.
/**
 * @brief Loads OpenGL entry points and tracks the drawing state used by BuildOpenGLRenderer.
 */

class BuildGLCore
{
public:
    /**
     * @brief Selects the texture filtering and wrapping settings used when an ART tile is drawn.
     */

    enum class Sampler
    {
        NearestRepeat,
        LinearRepeat,
        LinearClamp,
        NearestClamp
    };

    BuildGLCore() = default;
    BuildGLCore(const BuildGLCore &) = delete;
    BuildGLCore &operator=(const BuildGLCore &) = delete;

    // The host context must be current. Returns false and fills error if the
    // context is older than OpenGL 3.3 or the shader cannot be built.
    /**
     * @brief Loads the OpenGL entry points after the host has made a graphics context current.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Initialize(std::string *error);
    /**
     * @brief Clears the loaded OpenGL entry points and tracked drawing state.
     */

    void Shutdown() noexcept;
    bool IsReady() const noexcept { return ready_; }

    // Pass-through calls that also keep the cached state consistent.
    void Viewport(GLint x, GLint y, GLsizei width, GLsizei height);
    void ClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
    void Clear(GLbitfield mask);
    void Scissor(GLint x, GLint y, GLsizei width, GLsizei height);
    void DepthMask(GLboolean enabled);
    void DepthFunc(GLenum function);
    void BlendFunc(GLenum source, GLenum destination);
    void AlphaFunc(GLenum function, GLfloat reference);
    void Enable(GLenum capability);
    void Disable(GLenum capability);
    void LineWidth(GLfloat width);
    void ClipPlane(GLenum plane, const GLdouble *equation);

    void GenTextures(GLsizei count, GLuint *textures);
    void DeleteTextures(GLsizei count, const GLuint *textures);
    void BindTexture(GLenum target, GLuint texture);
    void SetSampler(Sampler sampler);
    void TexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width,
                    GLsizei height, GLint border, GLenum format, GLenum type,
                    const void *pixels);
    void PixelStorei(GLenum name, GLint value);
    void CopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                           GLint x, GLint y, GLsizei width, GLsizei height);
    void ReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format,
                    GLenum type, void *pixels);
    GLenum GetError();
    const GLubyte *GetString(GLenum name);
    void Flush();

    // Matrix stack, using the fixed-function conventions (column-major,
    // post-multiplied).
    void MatrixMode(GLenum mode);
    void LoadIdentity();
    void PushMatrix();
    void PopMatrix();
    void Frustum(double left, double right, double bottom, double top,
                 double nearPlane, double farPlane);
    void Ortho(double left, double right, double bottom, double top,
               double nearPlane, double farPlane);
    void Rotated(double degrees, double x, double y, double z);
    void Translated(double x, double y, double z);
    void GetDoublev(GLenum name, GLdouble *values) const;

    // Saves and restores the cached draw state (the equivalent of
    // glPushAttrib/glPopAttrib for the state the renderer uses).
    void PushState();
    void PopState();

    void Color4f(float r, float g, float b, float a);
    void Color3ub(std::uint8_t r, std::uint8_t g, std::uint8_t b);
    void TexCoord2f(float u, float v) { u_ = u; v_ = v; }
    void TexCoord2d(double u, double v)
    {
        u_ = static_cast<float>(u);
        v_ = static_cast<float>(v);
    }

    // Primitive assembly. Quads, triangles, triangle fans and strips are
    // accepted and converted to a triangle list.
    void Begin(GLenum mode);
    void End();
    void Vertex2f(float x, float y) { Vertex(x, y, 0.0f); }
    void Vertex3d(double x, double y, double z)
    {
        Vertex(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
    }

    // Draws anything still batched. Call before the frame ends and before any
    // other code issues GL calls on the same context.
    void FlushBatch();

    // Forces the cached state onto the context. Call once at the start of a
    // frame in case other code (for example a UI overlay) touched GL state.
    void ResetState();

private:
    struct Vertex3
    {
        float x, y, z;
        float u, v;
        std::uint8_t color[4];
    };

    struct DrawState
    {
        bool depthTest = false;
        bool depthMask = true;
        bool blend = false;
        bool scissor = false;
        bool cullFace = false;
        bool textured = false;
        bool alphaTest = false;
        bool clip = false;
        float alphaReference = 0.0f;
        GLenum blendSource = GL_ONE;
        GLenum blendDestination = GL_ZERO;
        GLenum depthFunction = GL_LESS;
        GLuint texture = 0;
        Sampler sampler = Sampler::NearestRepeat;
    };

    using Matrix = std::array<double, 16>;

    void Vertex(float x, float y, float z);
    static bool *CapabilityFlag(DrawState &state, GLenum capability) noexcept;
    void SetCapability(GLenum capability, bool enabled);
    void ApplyCapability(GLenum capability, bool enabled);
    void ApplyDrawState(const DrawState &state);
    Matrix &CurrentMatrix() noexcept;
    const Matrix &CurrentMatrix(GLenum mode) const noexcept;
    void Multiply(const Matrix &right);
    static Matrix Identity() noexcept;

    GladGLContext gl_{};
    bool ready_ = false;
    GLuint program_ = 0;
    GLuint vertexArray_ = 0;
    GLuint vertexBuffer_ = 0;
    std::array<GLuint, 4> samplers_{};
    GLint mvpLocation_ = -1;
    GLint texturedLocation_ = -1;
    GLint alphaReferenceLocation_ = -1;
    GLint clipEnabledLocation_ = -1;
    GLint clipPlaneLocation_ = -1;

    DrawState state_;
    std::vector<DrawState> stateStack_;
    std::array<double, 4> clipPlane_{};
    Matrix modelView_ = Identity();
    Matrix projection_ = Identity();
    std::vector<Matrix> modelViewStack_;
    std::vector<Matrix> projectionStack_;
    GLenum matrixMode_ = BGL_MODELVIEW;

    std::vector<Vertex3> batch_;
    std::vector<Vertex3> primitive_;
    GLenum primitiveMode_ = 0;
    std::uint8_t color_[4] = { 255, 255, 255, 255 };
    float u_ = 0.0f;
    float v_ = 0.0f;
    std::size_t batchLimit_ = 1u << 16;
};
