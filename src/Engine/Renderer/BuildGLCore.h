/**
 * @file BuildGLCore.h
 * @brief Loads the OpenGL entry points used by the engine renderer.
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
 * @brief Loads the OpenGL entry points used by the engine renderer.
 */
class BuildGLCore
{
public:
    /**
     * @brief Lists the values used for sampler.
     */
    enum class Sampler
    {
        NearestRepeat,
        LinearRepeat,
        LinearClamp,
        NearestClamp
    };

    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildGLCore() = default;
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildGLCore(const BuildGLCore &) = delete;
    BuildGLCore &operator=(const BuildGLCore &) = delete;

    // The host context must be current. Returns false and fills error if the
    // context is older than OpenGL 3.3 or the shader cannot be built.
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(std::string *error);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Checks whether ready is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsReady() const noexcept { return ready_; }

    // Pass-through calls that also keep the cached state consistent.
    /**
     * @brief Handles viewport for this object.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void Viewport(GLint x, GLint y, GLsizei width, GLsizei height);
    /**
     * @brief Clears color and removes its previous state.
     * @param r The r value used by this operation.
     * @param g The g value used by this operation.
     * @param b The b value used by this operation.
     * @param a The a value used by this operation.
     */
    void ClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
    /**
     * @brief Handles clear for this object.
     * @param mask The mask value used by this operation.
     */
    void Clear(GLbitfield mask);
    /**
     * @brief Handles scissor for this object.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void Scissor(GLint x, GLint y, GLsizei width, GLsizei height);
    /**
     * @brief Handles depth mask for this object.
     * @param enabled The enabled value used by this operation.
     */
    void DepthMask(GLboolean enabled);
    /**
     * @brief Handles depth func for this object.
     * @param function The function value used by this operation.
     */
    void DepthFunc(GLenum function);
    /**
     * @brief Handles blend func for this object.
     * @param source The source value used by this operation.
     * @param destination The destination value used by this operation.
     */
    void BlendFunc(GLenum source, GLenum destination);
    /**
     * @brief Handles alpha func for this object.
     * @param function The function value used by this operation.
     * @param reference The reference value used by this operation.
     */
    void AlphaFunc(GLenum function, GLfloat reference);
    /**
     * @brief Handles enable for this object.
     * @param capability The capability value used by this operation.
     */
    void Enable(GLenum capability);
    /**
     * @brief Handles disable for this object.
     * @param capability The capability value used by this operation.
     */
    void Disable(GLenum capability);
    /**
     * @brief Handles line width for this object.
     * @param width Width in pixels.
     */
    void LineWidth(GLfloat width);
    /**
     * @brief Handles clip plane for this object.
     * @param plane The plane value used by this operation.
     * @param equation The equation value used by this operation.
     */
    void ClipPlane(GLenum plane, const GLdouble *equation);

    /**
     * @brief Handles gen textures for this object.
     * @param count The count value used by this operation.
     * @param textures The textures value used by this operation.
     */
    void GenTextures(GLsizei count, GLuint *textures);
    /**
     * @brief Handles delete textures for this object.
     * @param count The count value used by this operation.
     * @param textures The textures value used by this operation.
     */
    void DeleteTextures(GLsizei count, const GLuint *textures);
    /**
     * @brief Handles bind texture for this object.
     * @param target The target value used by this operation.
     * @param texture Texture index used for this surface.
     */
    void BindTexture(GLenum target, GLuint texture);
    /**
     * @brief Sets the sampler to the value supplied by the caller.
     * @param sampler The sampler value used by this operation.
     */
    void SetSampler(Sampler sampler);
    /**
     * @brief Handles tex image2 d for this object.
     * @param target The target value used by this operation.
     * @param level The level value used by this operation.
     * @param internalFormat The internal format value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param border The border value used by this operation.
     * @param format The format value used by this operation.
     * @param type The type value used by this operation.
     * @param pixels The pixels value used by this operation.
     */
    void TexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width,
                    GLsizei height, GLint border, GLenum format, GLenum type,
                    const void *pixels);
    /**
     * @brief Handles pixel storei for this object.
     * @param name The name value used by this operation.
     * @param value The value value used by this operation.
     */
    void PixelStorei(GLenum name, GLint value);
    /**
     * @brief Handles copy tex sub image2 d for this object.
     * @param target The target value used by this operation.
     * @param level The level value used by this operation.
     * @param xoffset The xoffset value used by this operation.
     * @param yoffset The yoffset value used by this operation.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void CopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                           GLint x, GLint y, GLsizei width, GLsizei height);
    /**
     * @brief Handles read pixels for this object.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param format The format value used by this operation.
     * @param type The type value used by this operation.
     * @param pixels The pixels value used by this operation.
     */
    void ReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format,
                    GLenum type, void *pixels);
    /**
     * @brief Returns the current error.
     * @return The error value.
     */
    GLenum GetError();
    /**
     * @brief Returns the current string.
     * @param name The name value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const GLubyte *GetString(GLenum name);
    /**
     * @brief Handles flush for this object.
     */
    void Flush();

    // Matrix stack, using the fixed-function conventions (column-major,
    // post-multiplied).
    /**
     * @brief Handles matrix mode for this object.
     * @param mode The mode value used by this operation.
     */
    void MatrixMode(GLenum mode);
    /**
     * @brief Loads identity from the configured game data.
     */
    void LoadIdentity();
    /**
     * @brief Handles push matrix for this object.
     */
    void PushMatrix();
    /**
     * @brief Handles pop matrix for this object.
     */
    void PopMatrix();
    /**
     * @brief Handles frustum for this object.
     * @param left The left value used by this operation.
     * @param right The right value used by this operation.
     * @param bottom The bottom value used by this operation.
     * @param top The top value used by this operation.
     * @param nearPlane The near plane value used by this operation.
     * @param farPlane The far plane value used by this operation.
     */
    void Frustum(double left, double right, double bottom, double top,
                 double nearPlane, double farPlane);
    /**
     * @brief Handles ortho for this object.
     * @param left The left value used by this operation.
     * @param right The right value used by this operation.
     * @param bottom The bottom value used by this operation.
     * @param top The top value used by this operation.
     * @param nearPlane The near plane value used by this operation.
     * @param farPlane The far plane value used by this operation.
     */
    void Ortho(double left, double right, double bottom, double top,
               double nearPlane, double farPlane);
    /**
     * @brief Handles rotated for this object.
     * @param degrees The degrees value used by this operation.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param z Height in world coordinates.
     */
    void Rotated(double degrees, double x, double y, double z);
    /**
     * @brief Handles translated for this object.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param z Height in world coordinates.
     */
    void Translated(double x, double y, double z);
    /**
     * @brief Returns the current doublev.
     * @param name The name value used by this operation.
     * @param values The values value used by this operation.
     */
    void GetDoublev(GLenum name, GLdouble *values) const;

    // Saves and restores the cached draw state (the equivalent of
    // glPushAttrib/glPopAttrib for the state the renderer uses).
    /**
     * @brief Handles push state for this object.
     */
    void PushState();
    /**
     * @brief Handles pop state for this object.
     */
    void PopState();

    /**
     * @brief Handles color4f for this object.
     * @param r The r value used by this operation.
     * @param g The g value used by this operation.
     * @param b The b value used by this operation.
     * @param a The a value used by this operation.
     */
    void Color4f(float r, float g, float b, float a);
    /**
     * @brief Handles color3ub for this object.
     * @param r The r value used by this operation.
     * @param g The g value used by this operation.
     * @param b The b value used by this operation.
     */
    void Color3ub(std::uint8_t r, std::uint8_t g, std::uint8_t b);
    /**
     * @brief Handles tex coord2f for this object.
     * @param u The u value used by this operation.
     * @param v The v value used by this operation.
     */
    void TexCoord2f(float u, float v) { u_ = u; v_ = v; }
    /**
     * @brief Handles tex coord2d for this object.
     * @param u The u value used by this operation.
     * @param v The v value used by this operation.
     */
    void TexCoord2d(double u, double v)
    {
        u_ = static_cast<float>(u);
        v_ = static_cast<float>(v);
    }

    // Primitive assembly. Quads, triangles, triangle fans and strips are
    // accepted and converted to a triangle list.
    /**
     * @brief Handles begin for this object.
     * @param mode The mode value used by this operation.
     */
    void Begin(GLenum mode);
    /**
     * @brief Handles end for this object.
     */
    void End();
    /**
     * @brief Handles vertex2f for this object.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     */
    void Vertex2f(float x, float y) { Vertex(x, y, 0.0f); }
    /**
     * @brief Handles vertex3d for this object.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param z Height in world coordinates.
     */
    void Vertex3d(double x, double y, double z)
    {
        Vertex(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
    }

    // Draws anything still batched. Call before the frame ends and before any
    // other code issues GL calls on the same context.
    /**
     * @brief Handles flush batch for this object.
     */
    void FlushBatch();

    // Forces the cached state onto the context. Call once at the start of a
    // frame in case other code (for example a UI overlay) touched GL state.
    /**
     * @brief Handles reset state for this object.
     */
    void ResetState();

private:
    /**
     * @brief Stores the vertex3 data used by this part of NeoBuild.
     */
    struct Vertex3
    {
        float x, y, z;
        float u, v;
        std::uint8_t color[4];
    };

    /**
     * @brief Stores the draw state data used by this part of NeoBuild.
     */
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

    /**
     * @brief Handles vertex for this object.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param z Height in world coordinates.
     */
    void Vertex(float x, float y, float z);
    /**
     * @brief Handles capability flag for this object.
     * @param state The state value used by this operation.
     * @param capability The capability value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool *CapabilityFlag(DrawState &state, GLenum capability) noexcept;
    /**
     * @brief Sets the capability to the value supplied by the caller.
     * @param capability The capability value used by this operation.
     * @param enabled The enabled value used by this operation.
     */
    void SetCapability(GLenum capability, bool enabled);
    /**
     * @brief Applies capability to the current object or world.
     * @param capability The capability value used by this operation.
     * @param enabled The enabled value used by this operation.
     */
    void ApplyCapability(GLenum capability, bool enabled);
    /**
     * @brief Applies draw state to the current object or world.
     * @param state The state value used by this operation.
     */
    void ApplyDrawState(const DrawState &state);
    /**
     * @brief Handles current matrix for this object.
     * @return Reference to the current current matrix.
     */
    Matrix &CurrentMatrix() noexcept;
    /**
     * @brief Handles current matrix for this object.
     * @param mode The mode value used by this operation.
     * @return Reference to the current current matrix.
     */
    const Matrix &CurrentMatrix(GLenum mode) const noexcept;
    /**
     * @brief Handles multiply for this object.
     * @param right The right value used by this operation.
     */
    void Multiply(const Matrix &right);
    /**
     * @brief Handles identity for this object.
     * @return The identity value.
     */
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
