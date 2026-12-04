/**
 * @file BuildGLCore.cpp
 * @brief Loads the OpenGL entry points used by the engine renderer.
 */
#include "BuildGLCore.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>

static const char *const VertexShaderSource = R"(#version 330 core
/**
 * @brief Handles layout for this part of NeoBuild.
 * @param location The location value used by this operation.
 * @return The layout value.
 */
layout(location = 0) in vec3 aPosition;
/**
 * @brief Handles layout for this part of NeoBuild.
 * @param location The location value used by this operation.
 * @return The layout value.
 */
layout(location = 1) in vec2 aTexCoord;
/**
 * @brief Handles layout for this part of NeoBuild.
 * @param location The location value used by this operation.
 * @return The layout value.
 */
layout(location = 2) in vec4 aColor;
uniform mat4 uMvp;
uniform vec4 uClipPlane;
uniform int uClipEnabled;
out vec2 vTexCoord;
out vec4 vColor;
/**
 * @brief Starts the program and passes control to the selected application.
 */
void main()
{
    gl_Position = uMvp * vec4(aPosition, 1.0);
    vTexCoord = aTexCoord;
    vColor = aColor;
    gl_ClipDistance[0] = uClipEnabled != 0 ? dot(uClipPlane, vec4(aPosition, 1.0)) : 1.0;
}
)";

static const char *const FragmentShaderSource = R"(#version 330 core
in vec2 vTexCoord;
in vec4 vColor;
uniform sampler2D uTexture;
uniform int uTextured;
uniform float uAlphaReference;
out vec4 fragColor;
/**
 * @brief Starts the program and passes control to the selected application.
 */
void main()
{
    vec4 color = vColor;
    if (uTextured != 0) color *= texture(uTexture, vTexCoord);
    if (color.a <= uAlphaReference) discard;
    fragColor = color;
}
)";

/**
 * @brief Handles to byte for this part of NeoBuild.
 * @param value Value to set or check.
 * @return The to byte value.
 */
static std::uint8_t ToByte(float value) noexcept
{
    return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
}

bool BuildGLCore::Initialize(std::string *error)
{
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    Shutdown();
    if (!gladLoadGLContext(&gl_, reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress)) ||
        !gl_.VERSION_3_3)
    {
        if (error) *error = "OpenGL 3.3 core profile is required";
        return false;
    }

    const auto compile = [&](GLenum type, const char *source) -> GLuint
    {
        const GLuint shader = gl_.CreateShader(type);
        /**
         * @brief Handles shader source for this part of NeoBuild.
         * @param shader The shader value used by this operation.
         * @param source Source data used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The shader source value.
         */
        gl_.ShaderSource(shader, 1, &source, nullptr);
        /**
         * @brief Handles compile shader for this part of NeoBuild.
         * @param shader The shader value used by this operation.
         * @return The compile shader value.
         */
        gl_.CompileShader(shader);
        GLint status = 0;
        /**
         * @brief Returns the current shaderiv.
         * @param shader The shader value used by this operation.
         * @param GL_COMPILE_STATUS The gl_compile_status value used by this operation.
         * @param status The status value used by this operation.
         * @return The get shaderiv value.
         */
        gl_.GetShaderiv(shader, GL_COMPILE_STATUS, &status);
        if (status != GL_TRUE)
        {
            char log[1024] = {};
            /**
             * @brief Returns the current shader info log.
             * @param shader The shader value used by this operation.
             * @param nullptr The nullptr value used by this operation.
             * @param log The log value used by this operation.
             * @return The get shader info log value.
             */
            gl_.GetShaderInfoLog(shader, sizeof(log) - 1, nullptr, log);
            if (error) *error = std::string("shader compile failed: ") + log;
            /**
             * @brief Handles delete shader for this part of NeoBuild.
             * @param shader The shader value used by this operation.
             * @return The delete shader value.
             */
            gl_.DeleteShader(shader);
            return 0;
        }
        return shader;
    };

    const GLuint vertexShader = compile(GL_VERTEX_SHADER, VertexShaderSource);
    const GLuint fragmentShader = vertexShader ? compile(GL_FRAGMENT_SHADER, FragmentShaderSource) : 0;
    if (!vertexShader || !fragmentShader)
    {
        if (vertexShader) gl_.DeleteShader(vertexShader);
        return false;
    }

    program_ = gl_.CreateProgram();
    /**
     * @brief Handles attach shader for this part of NeoBuild.
     * @param program_ The program_ value used by this operation.
     * @param vertexShader The vertex shader value used by this operation.
     * @return The attach shader value.
     */
    gl_.AttachShader(program_, vertexShader);
    /**
     * @brief Handles attach shader for this part of NeoBuild.
     * @param program_ The program_ value used by this operation.
     * @param fragmentShader The fragment shader value used by this operation.
     * @return The attach shader value.
     */
    gl_.AttachShader(program_, fragmentShader);
    /**
     * @brief Handles link program for this part of NeoBuild.
     * @param program_ The program_ value used by this operation.
     * @return The link program value.
     */
    gl_.LinkProgram(program_);
    /**
     * @brief Handles delete shader for this part of NeoBuild.
     * @param vertexShader The vertex shader value used by this operation.
     * @return The delete shader value.
     */
    gl_.DeleteShader(vertexShader);
    /**
     * @brief Handles delete shader for this part of NeoBuild.
     * @param fragmentShader The fragment shader value used by this operation.
     * @return The delete shader value.
     */
    gl_.DeleteShader(fragmentShader);
    GLint linked = 0;
    /**
     * @brief Returns the current programiv.
     * @param program_ The program_ value used by this operation.
     * @param GL_LINK_STATUS The gl_link_status value used by this operation.
     * @param linked The linked value used by this operation.
     * @return The get programiv value.
     */
    gl_.GetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE)
    {
        char log[1024] = {};
        /**
         * @brief Returns the current program info log.
         * @param program_ The program_ value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param log The log value used by this operation.
         * @return The get program info log value.
         */
        gl_.GetProgramInfoLog(program_, sizeof(log) - 1, nullptr, log);
        if (error) *error = std::string("shader link failed: ") + log;
        /**
         * @brief Handles delete program for this part of NeoBuild.
         * @param program_ The program_ value used by this operation.
         * @return The delete program value.
         */
        gl_.DeleteProgram(program_);
        program_ = 0;
        return false;
    }

    mvpLocation_ = gl_.GetUniformLocation(program_, "uMvp");
    texturedLocation_ = gl_.GetUniformLocation(program_, "uTextured");
    alphaReferenceLocation_ = gl_.GetUniformLocation(program_, "uAlphaReference");
    clipEnabledLocation_ = gl_.GetUniformLocation(program_, "uClipEnabled");
    clipPlaneLocation_ = gl_.GetUniformLocation(program_, "uClipPlane");
    /**
     * @brief Handles use program for this part of NeoBuild.
     * @param program_ The program_ value used by this operation.
     * @return The use program value.
     */
    gl_.UseProgram(program_);
    /**
     * @brief Handles uniform1i for this part of NeoBuild.
     * @return The uniform1i value.
     */
    gl_.Uniform1i(gl_.GetUniformLocation(program_, "uTexture"), 0);

    /**
     * @brief Handles gen vertex arrays for this part of NeoBuild.
     * @param vertexArray_ The vertex array_ value used by this operation.
     * @return The gen vertex arrays value.
     */
    gl_.GenVertexArrays(1, &vertexArray_);
    /**
     * @brief Handles gen buffers for this part of NeoBuild.
     * @param vertexBuffer_ The vertex buffer_ value used by this operation.
     * @return The gen buffers value.
     */
    gl_.GenBuffers(1, &vertexBuffer_);
    /**
     * @brief Handles bind vertex array for this part of NeoBuild.
     * @param vertexArray_ The vertex array_ value used by this operation.
     * @return The bind vertex array value.
     */
    gl_.BindVertexArray(vertexArray_);
    /**
     * @brief Handles bind buffer for this part of NeoBuild.
     * @param GL_ARRAY_BUFFER The gl_array_buffer value used by this operation.
     * @param vertexBuffer_ The vertex buffer_ value used by this operation.
     * @return The bind buffer value.
     */
    gl_.BindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    /**
     * @brief Handles enable vertex attrib array for this part of NeoBuild.
     * @return The enable vertex attrib array value.
     */
    gl_.EnableVertexAttribArray(0);
    /**
     * @brief Handles vertex attrib pointer for this part of NeoBuild.
     * @param GL_FLOAT The gl_float value used by this operation.
     * @param GL_FALSE The gl_false value used by this operation.
     * @return The vertex attrib pointer value.
     */
    gl_.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex3),
                            reinterpret_cast<const void *>(offsetof(Vertex3, x)));
    /**
     * @brief Handles enable vertex attrib array for this part of NeoBuild.
     * @return The enable vertex attrib array value.
     */
    gl_.EnableVertexAttribArray(1);
    /**
     * @brief Handles vertex attrib pointer for this part of NeoBuild.
     * @param GL_FLOAT The gl_float value used by this operation.
     * @param GL_FALSE The gl_false value used by this operation.
     * @return The vertex attrib pointer value.
     */
    gl_.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex3),
                            reinterpret_cast<const void *>(offsetof(Vertex3, u)));
    /**
     * @brief Handles enable vertex attrib array for this part of NeoBuild.
     * @return The enable vertex attrib array value.
     */
    gl_.EnableVertexAttribArray(2);
    /**
     * @brief Handles vertex attrib pointer for this part of NeoBuild.
     * @param GL_UNSIGNED_BYTE The gl_unsigned_byte value used by this operation.
     * @param GL_TRUE The gl_true value used by this operation.
     * @return The vertex attrib pointer value.
     */
    gl_.VertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex3),
                            reinterpret_cast<const void *>(offsetof(Vertex3, color)));

    /**
     * @brief Handles gen samplers for this part of NeoBuild.
     * @return The gen samplers value.
     */
    gl_.GenSamplers(static_cast<GLsizei>(samplers_.size()), samplers_.data());
    const GLenum filters[4] = { GL_NEAREST, GL_LINEAR, GL_LINEAR, GL_NEAREST };
    const GLenum wraps[4] = { GL_REPEAT, GL_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
    for (std::size_t index = 0; index < samplers_.size(); ++index)
    {
        /**
         * @brief Handles sampler parameteri for this part of NeoBuild.
         * @param samplers_ The samplers_ value used by this operation.
         * @param GL_TEXTURE_MIN_FILTER The gl_texture_min_filter value used by this operation.
         * @return The sampler parameteri value.
         */
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_MIN_FILTER, static_cast<GLint>(filters[index]));
        /**
         * @brief Handles sampler parameteri for this part of NeoBuild.
         * @param samplers_ The samplers_ value used by this operation.
         * @param GL_TEXTURE_MAG_FILTER The gl_texture_mag_filter value used by this operation.
         * @return The sampler parameteri value.
         */
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_MAG_FILTER, static_cast<GLint>(filters[index]));
        /**
         * @brief Handles sampler parameteri for this part of NeoBuild.
         * @param samplers_ The samplers_ value used by this operation.
         * @param GL_TEXTURE_WRAP_S The gl_texture_wrap_s value used by this operation.
         * @return The sampler parameteri value.
         */
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_WRAP_S, static_cast<GLint>(wraps[index]));
        /**
         * @brief Handles sampler parameteri for this part of NeoBuild.
         * @param samplers_ The samplers_ value used by this operation.
         * @param GL_TEXTURE_WRAP_T The gl_texture_wrap_t value used by this operation.
         * @return The sampler parameteri value.
         */
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_WRAP_T, static_cast<GLint>(wraps[index]));
    }

    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_CLIP_DISTANCE0 The gl_clip_distance0 value used by this operation.
     * @return The enable value.
     */
    gl_.Enable(GL_CLIP_DISTANCE0);
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The reserve value.
     */
    batch_.reserve(batchLimit_ + 6u);
    ready_ = true;
    /**
     * @brief Handles reset state for this part of NeoBuild.
     * @return The reset state value.
     */
    ResetState();
    return true;
}

void BuildGLCore::Shutdown() noexcept
{
    if (ready_)
    {
        if (program_) gl_.DeleteProgram(program_);
        if (vertexBuffer_) gl_.DeleteBuffers(1, &vertexBuffer_);
        if (vertexArray_) gl_.DeleteVertexArrays(1, &vertexArray_);
        /**
         * @brief Handles delete samplers for this part of NeoBuild.
         * @return The delete samplers value.
         */
        gl_.DeleteSamplers(static_cast<GLsizei>(samplers_.size()), samplers_.data());
    }
    program_ = 0;
    vertexBuffer_ = 0;
    vertexArray_ = 0;
    samplers_ = {};
    ready_ = false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    batch_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    primitive_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    stateStack_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    modelViewStack_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    projectionStack_.clear();
    modelView_ = Identity();
    projection_ = Identity();
    state_ = DrawState{};
}

void BuildGLCore::ResetState()
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    batch_.clear();
    state_ = DrawState{};
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    stateStack_.clear();
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_CLIP_DISTANCE0 The gl_clip_distance0 value used by this operation.
     * @return The enable value.
     */
    gl_.Enable(GL_CLIP_DISTANCE0);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The disable value.
     */
    gl_.Disable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_TRUE The gl_true value used by this operation.
     * @return The depth mask value.
     */
    gl_.DepthMask(GL_TRUE);
    /**
     * @brief Handles depth func for this part of NeoBuild.
     * @param GL_LESS The gl_less value used by this operation.
     * @return The depth func value.
     */
    gl_.DepthFunc(GL_LESS);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_BLEND The gl_blend value used by this operation.
     * @return The disable value.
     */
    gl_.Disable(GL_BLEND);
    /**
     * @brief Handles blend func for this part of NeoBuild.
     * @param GL_ONE The gl_one value used by this operation.
     * @param GL_ZERO The gl_zero value used by this operation.
     * @return The blend func value.
     */
    gl_.BlendFunc(GL_ONE, GL_ZERO);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_.Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_CULL_FACE The gl_cull_face value used by this operation.
     * @return The disable value.
     */
    gl_.Disable(GL_CULL_FACE);
    /**
     * @brief Handles pixel storei for this part of NeoBuild.
     * @param GL_UNPACK_ALIGNMENT The gl_unpack_alignment value used by this operation.
     * @return The pixel storei value.
     */
    gl_.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
}

BuildGLCore::Matrix BuildGLCore::Identity() noexcept
{
    Matrix matrix{};
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0;
    return matrix;
}

/**
 * @brief Handles current matrix for this part of NeoBuild.
 * @return The current matrix value.
 */
BuildGLCore::Matrix &BuildGLCore::CurrentMatrix() noexcept
{
    return matrixMode_ == BGL_PROJECTION ? projection_ : modelView_;
}

/**
 * @brief Handles current matrix for this part of NeoBuild.
 * @param mode The mode value used by this operation.
 * @return The current matrix value.
 */
const BuildGLCore::Matrix &BuildGLCore::CurrentMatrix(GLenum mode) const noexcept
{
    return mode == BGL_PROJECTION_MATRIX ? projection_ : modelView_;
}

void BuildGLCore::Multiply(const Matrix &right)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    Matrix &current = CurrentMatrix();
    Matrix result{};
    for (std::size_t column = 0; column < 4; ++column)
        for (std::size_t row = 0; row < 4; ++row)
        {
            double sum = 0.0;
            for (std::size_t k = 0; k < 4; ++k)
                sum += current[k * 4 + row] * right[column * 4 + k];
            result[column * 4 + row] = sum;
        }
    current = result;
}

void BuildGLCore::MatrixMode(GLenum mode)
{
    matrixMode_ = mode == BGL_PROJECTION ? BGL_PROJECTION : BGL_MODELVIEW;
}

void BuildGLCore::LoadIdentity()
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles current matrix for this part of NeoBuild.
     * @return The current matrix value.
     */
    CurrentMatrix() = Identity();
}

void BuildGLCore::PushMatrix()
{
    if (matrixMode_ == BGL_PROJECTION) projectionStack_.push_back(projection_);
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param modelView_ The model view_ value used by this operation.
     * @return The push_back value.
     */
    else modelViewStack_.push_back(modelView_);
}

void BuildGLCore::PopMatrix()
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    if (matrixMode_ == BGL_PROJECTION)
    {
        if (projectionStack_.empty()) return;
        projection_ = projectionStack_.back();
        /**
         * @brief Handles pop_back for this part of NeoBuild.
         * @return The pop_back value.
         */
        projectionStack_.pop_back();
    }
    else
    {
        if (modelViewStack_.empty()) return;
        modelView_ = modelViewStack_.back();
        /**
         * @brief Handles pop_back for this part of NeoBuild.
         * @return The pop_back value.
         */
        modelViewStack_.pop_back();
    }
}

void BuildGLCore::Frustum(double left, double right, double bottom, double top,
                          double nearPlane, double farPlane)
{
    Matrix m{};
    m[0] = 2.0 * nearPlane / (right - left);
    m[5] = 2.0 * nearPlane / (top - bottom);
    m[8] = (right + left) / (right - left);
    m[9] = (top + bottom) / (top - bottom);
    m[10] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    m[11] = -1.0;
    m[14] = -2.0 * farPlane * nearPlane / (farPlane - nearPlane);
    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param m The m value used by this operation.
     * @return The multiply value.
     */
    Multiply(m);
}

void BuildGLCore::Ortho(double left, double right, double bottom, double top,
                        double nearPlane, double farPlane)
{
    Matrix m = Identity();
    m[0] = 2.0 / (right - left);
    m[5] = 2.0 / (top - bottom);
    m[10] = -2.0 / (farPlane - nearPlane);
    m[12] = -(right + left) / (right - left);
    m[13] = -(top + bottom) / (top - bottom);
    m[14] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param m The m value used by this operation.
     * @return The multiply value.
     */
    Multiply(m);
}

void BuildGLCore::Rotated(double degrees, double x, double y, double z)
{
    const double length = std::sqrt(x * x + y * y + z * z);
    if (length <= 0.0) return;
    x /= length;
    y /= length;
    z /= length;
    const double radians = degrees * 3.14159265358979323846 / 180.0;
    const double c = std::cos(radians);
    const double s = std::sin(radians);
    const double t = 1.0 - c;
    Matrix m = Identity();
    m[0] = t * x * x + c;
    m[1] = t * x * y + s * z;
    m[2] = t * x * z - s * y;
    m[4] = t * x * y - s * z;
    m[5] = t * y * y + c;
    m[6] = t * y * z + s * x;
    m[8] = t * x * z + s * y;
    m[9] = t * y * z - s * x;
    m[10] = t * z * z + c;
    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param m The m value used by this operation.
     * @return The multiply value.
     */
    Multiply(m);
}

void BuildGLCore::Translated(double x, double y, double z)
{
    Matrix m = Identity();
    m[12] = x;
    m[13] = y;
    m[14] = z;
    /**
     * @brief Handles multiply for this part of NeoBuild.
     * @param m The m value used by this operation.
     * @return The multiply value.
     */
    Multiply(m);
}

void BuildGLCore::GetDoublev(GLenum name, GLdouble *values) const
{
    const Matrix &matrix = CurrentMatrix(name);
    std::copy(matrix.begin(), matrix.end(), values);
}

void BuildGLCore::ApplyCapability(GLenum capability, bool enabled)
{
    if (enabled) gl_.Enable(capability);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param capability The capability value used by this operation.
     * @return The disable value.
     */
    else gl_.Disable(capability);
}

void BuildGLCore::ApplyDrawState(const DrawState &target)
{
    if (target.depthTest != state_.depthTest) ApplyCapability(GL_DEPTH_TEST, target.depthTest);
    if (target.depthMask != state_.depthMask) gl_.DepthMask(target.depthMask ? GL_TRUE : GL_FALSE);
    if (target.depthFunction != state_.depthFunction) gl_.DepthFunc(target.depthFunction);
    if (target.blend != state_.blend) ApplyCapability(GL_BLEND, target.blend);
    if (target.blendSource != state_.blendSource || target.blendDestination != state_.blendDestination)
        /**
         * @brief Handles blend func for this part of NeoBuild.
         * @param blendSource The blend source value used by this operation.
         * @param blendDestination The blend destination value used by this operation.
         * @return The blend func value.
         */
        gl_.BlendFunc(target.blendSource, target.blendDestination);
    if (target.scissor != state_.scissor) ApplyCapability(GL_SCISSOR_TEST, target.scissor);
    if (target.cullFace != state_.cullFace) ApplyCapability(GL_CULL_FACE, target.cullFace);
    state_ = target;
}

void BuildGLCore::PushState()
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param state_ The state_ value used by this operation.
     * @return The push_back value.
     */
    stateStack_.push_back(state_);
}

void BuildGLCore::PopState()
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    if (stateStack_.empty()) return;
    const DrawState target = stateStack_.back();
    /**
     * @brief Handles pop_back for this part of NeoBuild.
     * @return The pop_back value.
     */
    stateStack_.pop_back();
    /**
     * @brief Applies draw state to the current object or world.
     * @param target The target value used by this operation.
     * @return The apply draw state value.
     */
    ApplyDrawState(target);
}

/**
 * @brief Handles capability flag for this part of NeoBuild.
 * @param state The state value used by this operation.
 * @param capability The capability value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool *BuildGLCore::CapabilityFlag(DrawState &state, GLenum capability) noexcept
{
    switch (capability)
    {
    case GL_DEPTH_TEST: return &state.depthTest;
    case GL_BLEND: return &state.blend;
    case GL_SCISSOR_TEST: return &state.scissor;
    case GL_CULL_FACE: return &state.cullFace;
    case GL_TEXTURE_2D: return &state.textured;
    case BGL_ALPHA_TEST: return &state.alphaTest;
    case BGL_CLIP_PLANE0: return &state.clip;
    default: return nullptr;
    }
}

void BuildGLCore::SetCapability(GLenum capability, bool enabled)
{
    DrawState target = state_;
    bool *flag = CapabilityFlag(target, capability);
    if (!flag || *flag == enabled) return;
    *flag = enabled;
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Applies draw state to the current object or world.
     * @param target The target value used by this operation.
     * @return The apply draw state value.
     */
    ApplyDrawState(target);
}

void BuildGLCore::Enable(GLenum capability)
{
    /**
     * @brief Sets the capability to the value supplied by the caller.
     * @param capability The capability value used by this operation.
     * @param true The true value used by this operation.
     * @return The set capability value.
     */
    SetCapability(capability, true);
}

void BuildGLCore::Disable(GLenum capability)
{
    /**
     * @brief Sets the capability to the value supplied by the caller.
     * @param capability The capability value used by this operation.
     * @param false The false value used by this operation.
     * @return The set capability value.
     */
    SetCapability(capability, false);
}

void BuildGLCore::AlphaFunc(GLenum, GLfloat reference)
{
    if (state_.alphaReference == reference) return;
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    state_.alphaReference = reference;
}

void BuildGLCore::ClipPlane(GLenum, const GLdouble *equation)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    std::copy(equation, equation + 4, clipPlane_.begin());
}

void BuildGLCore::DepthMask(GLboolean enabled)
{
    DrawState target = state_;
    target.depthMask = enabled != GL_FALSE;
    if (target.depthMask == state_.depthMask) return;
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Applies draw state to the current object or world.
     * @param target The target value used by this operation.
     * @return The apply draw state value.
     */
    ApplyDrawState(target);
}

void BuildGLCore::DepthFunc(GLenum function)
{
    if (function == state_.depthFunction) return;
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles depth func for this part of NeoBuild.
     * @param function The function value used by this operation.
     * @return The depth func value.
     */
    gl_.DepthFunc(function);
    state_.depthFunction = function;
}

void BuildGLCore::BlendFunc(GLenum source, GLenum destination)
{
    if (source == state_.blendSource && destination == state_.blendDestination) return;
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles blend func for this part of NeoBuild.
     * @param source Source data used by this operation.
     * @param destination Destination for the data or object.
     * @return The blend func value.
     */
    gl_.BlendFunc(source, destination);
    state_.blendSource = source;
    state_.blendDestination = destination;
}

void BuildGLCore::Viewport(GLint x, GLint y, GLsizei width, GLsizei height)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles viewport for this part of NeoBuild.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return The viewport value.
     */
    gl_.Viewport(x, y, width, height);
}

void BuildGLCore::ClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
    /**
     * @brief Clears color and removes its previous state.
     * @param r The r value used by this operation.
     * @param g The g value used by this operation.
     * @param b The b value used by this operation.
     * @param a The a value used by this operation.
     * @return The clear color value.
     */
    gl_.ClearColor(r, g, b, a);
}

void BuildGLCore::Clear(GLbitfield mask)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    // The depth buffer can only be cleared while depth writes are enabled.
    if ((mask & GL_DEPTH_BUFFER_BIT) != 0 && !state_.depthMask) gl_.DepthMask(GL_TRUE);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @param mask The mask value used by this operation.
     * @return The clear value.
     */
    gl_.Clear(mask);
    if ((mask & GL_DEPTH_BUFFER_BIT) != 0 && !state_.depthMask) gl_.DepthMask(GL_FALSE);
}

void BuildGLCore::Scissor(GLint x, GLint y, GLsizei width, GLsizei height)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles scissor for this part of NeoBuild.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return The scissor value.
     */
    gl_.Scissor(x, y, width, height);
}

void BuildGLCore::LineWidth(GLfloat width)
{
    (void)width;
}

void BuildGLCore::GenTextures(GLsizei count, GLuint *textures)
{
    /**
     * @brief Handles gen textures for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @param textures The textures value used by this operation.
     * @return The gen textures value.
     */
    gl_.GenTextures(count, textures);
}

void BuildGLCore::DeleteTextures(GLsizei count, const GLuint *textures)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    for (GLsizei index = 0; index < count; ++index)
        if (textures[index] == state_.texture) state_.texture = 0;
    /**
     * @brief Handles delete textures for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @param textures The textures value used by this operation.
     * @return The delete textures value.
     */
    gl_.DeleteTextures(count, textures);
}

void BuildGLCore::BindTexture(GLenum, GLuint texture)
{
    if (texture == state_.texture) return;
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    state_.texture = texture;
}

void BuildGLCore::SetSampler(Sampler sampler)
{
    if (sampler == state_.sampler) return;
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    state_.sampler = sampler;
}

void BuildGLCore::TexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width,
                             GLsizei height, GLint border, GLenum format, GLenum type,
                             const void *pixels)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles active texture for this part of NeoBuild.
     * @param GL_TEXTURE0 The gl_texture0 value used by this operation.
     * @return The active texture value.
     */
    gl_.ActiveTexture(GL_TEXTURE0);
    /**
     * @brief Handles bind texture for this part of NeoBuild.
     * @param target The target value used by this operation.
     * @param texture The texture value used by this operation.
     * @return The bind texture value.
     */
    gl_.BindTexture(target, state_.texture);
    /**
     * @brief Handles tex image2 d for this part of NeoBuild.
     * @param target The target value used by this operation.
     * @param level The level value used by this operation.
     * @param internalFormat The internal format value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param border The border value used by this operation.
     * @param format The format value used by this operation.
     * @param type The type value used by this operation.
     * @param pixels The pixels value used by this operation.
     * @return The tex image2 d value.
     */
    gl_.TexImage2D(target, level, internalFormat, width, height, border, format, type, pixels);
}

void BuildGLCore::PixelStorei(GLenum name, GLint value)
{
    /**
     * @brief Handles pixel storei for this part of NeoBuild.
     * @param name Name of the item to find.
     * @param value Value to set or check.
     * @return The pixel storei value.
     */
    gl_.PixelStorei(name, value);
}

void BuildGLCore::CopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                                    GLint x, GLint y, GLsizei width, GLsizei height)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles active texture for this part of NeoBuild.
     * @param GL_TEXTURE0 The gl_texture0 value used by this operation.
     * @return The active texture value.
     */
    gl_.ActiveTexture(GL_TEXTURE0);
    /**
     * @brief Handles bind texture for this part of NeoBuild.
     * @param target The target value used by this operation.
     * @param texture The texture value used by this operation.
     * @return The bind texture value.
     */
    gl_.BindTexture(target, state_.texture);
    /**
     * @brief Handles copy tex sub image2 d for this part of NeoBuild.
     * @param target The target value used by this operation.
     * @param level The level value used by this operation.
     * @param xoffset The xoffset value used by this operation.
     * @param yoffset The yoffset value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return The copy tex sub image2 d value.
     */
    gl_.CopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height);
}

void BuildGLCore::ReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format,
                             GLenum type, void *pixels)
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles read pixels for this part of NeoBuild.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param format The format value used by this operation.
     * @param type The type value used by this operation.
     * @param pixels The pixels value used by this operation.
     * @return The read pixels value.
     */
    gl_.ReadPixels(x, y, width, height, format, type, pixels);
}

GLenum BuildGLCore::GetError()
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    return gl_.GetError();
}

/**
 * @brief Returns the current string.
 * @param name Name of the item to find.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const GLubyte *BuildGLCore::GetString(GLenum name)
{
    return gl_.GetString ? gl_.GetString(name) : nullptr;
}

void BuildGLCore::Flush()
{
    /**
     * @brief Handles flush batch for this part of NeoBuild.
     * @return The flush batch value.
     */
    FlushBatch();
    /**
     * @brief Handles flush for this part of NeoBuild.
     * @return The flush value.
     */
    gl_.Flush();
}

void BuildGLCore::Color4f(float r, float g, float b, float a)
{
    color_[0] = ToByte(r);
    color_[1] = ToByte(g);
    color_[2] = ToByte(b);
    color_[3] = ToByte(a);
}

void BuildGLCore::Color3ub(std::uint8_t r, std::uint8_t g, std::uint8_t b)
{
    color_[0] = r;
    color_[1] = g;
    color_[2] = b;
    color_[3] = 255;
}

void BuildGLCore::Begin(GLenum mode)
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    primitive_.clear();
    primitiveMode_ = mode;
}

void BuildGLCore::Vertex(float x, float y, float z)
{
    Vertex3 vertex{ x, y, z, u_, v_, { color_[0], color_[1], color_[2], color_[3] } };
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param vertex The vertex value used by this operation.
     * @return The push_back value.
     */
    primitive_.push_back(vertex);
}

void BuildGLCore::End()
{
    const std::vector<Vertex3> &p = primitive_;
    switch (primitiveMode_)
    {
    case GL_QUADS:
        for (std::size_t base = 0; base + 3 < p.size(); base += 4)
        {
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[base]);
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[base + 1]);
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[base + 2]);
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[base]);
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[base + 2]);
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[base + 3]);
        }
        break;
    case GL_TRIANGLES:
        /**
         * @brief Handles insert for this part of NeoBuild.
         * @return The insert value.
         */
        batch_.insert(batch_.end(), p.begin(), p.begin() + static_cast<std::ptrdiff_t>(p.size() / 3 * 3));
        break;
    case GL_TRIANGLE_FAN:
        for (std::size_t index = 1; index + 1 < p.size(); ++index)
        {
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[0]);
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[index]);
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[index + 1]);
        }
        break;
    case GL_TRIANGLE_STRIP:
        for (std::size_t index = 0; index + 2 < p.size(); ++index)
        {
            // Every second triangle is flipped so all keep the same winding.
            if ((index & 1u) == 0)
            {
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param p The p value used by this operation.
                 * @return The push_back value.
                 */
                batch_.push_back(p[index]);
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param p The p value used by this operation.
                 * @return The push_back value.
                 */
                batch_.push_back(p[index + 1]);
            }
            else
            {
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param p The p value used by this operation.
                 * @return The push_back value.
                 */
                batch_.push_back(p[index + 1]);
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param p The p value used by this operation.
                 * @return The push_back value.
                 */
                batch_.push_back(p[index]);
            }
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            batch_.push_back(p[index + 2]);
        }
        break;
    default:
        break;
    }
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    primitive_.clear();
    if (batch_.size() >= batchLimit_) FlushBatch();
}

void BuildGLCore::FlushBatch()
{
    if (batch_.empty() || !ready_) return;

    /**
     * @brief Handles use program for this part of NeoBuild.
     * @param program_ The program_ value used by this operation.
     * @return The use program value.
     */
    gl_.UseProgram(program_);
    /**
     * @brief Handles bind vertex array for this part of NeoBuild.
     * @param vertexArray_ The vertex array_ value used by this operation.
     * @return The bind vertex array value.
     */
    gl_.BindVertexArray(vertexArray_);
    /**
     * @brief Handles bind buffer for this part of NeoBuild.
     * @param GL_ARRAY_BUFFER The gl_array_buffer value used by this operation.
     * @param vertexBuffer_ The vertex buffer_ value used by this operation.
     * @return The bind buffer value.
     */
    gl_.BindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    /**
     * @brief Handles buffer data for this part of NeoBuild.
     * @param GL_ARRAY_BUFFER The gl_array_buffer value used by this operation.
     * @param GL_STREAM_DRAW The gl_stream_draw value used by this operation.
     * @return The buffer data value.
     */
    gl_.BufferData(GL_ARRAY_BUFFER,
                   static_cast<GLsizeiptr>(batch_.size() * sizeof(Vertex3)),
                   /**
                    * @brief Handles data for this part of NeoBuild.
                    * @return The data value.
                    */
                   batch_.data(), GL_STREAM_DRAW);

    float mvp[16];
    for (std::size_t column = 0; column < 4; ++column)
        for (std::size_t row = 0; row < 4; ++row)
        {
            double sum = 0.0;
            for (std::size_t k = 0; k < 4; ++k)
                sum += projection_[k * 4 + row] * modelView_[column * 4 + k];
            mvp[column * 4 + row] = static_cast<float>(sum);
        }
    /**
     * @brief Handles uniform matrix4fv for this part of NeoBuild.
     * @param mvpLocation_ The mvp location_ value used by this operation.
     * @param GL_FALSE The gl_false value used by this operation.
     * @param mvp The mvp value used by this operation.
     * @return The uniform matrix4fv value.
     */
    gl_.UniformMatrix4fv(mvpLocation_, 1, GL_FALSE, mvp);
    /**
     * @brief Handles uniform1i for this part of NeoBuild.
     * @param texturedLocation_ The textured location_ value used by this operation.
     * @return The uniform1i value.
     */
    gl_.Uniform1i(texturedLocation_, state_.textured ? 1 : 0);
    /**
     * @brief Handles uniform1f for this part of NeoBuild.
     * @param alphaReferenceLocation_ The alpha reference location_ value used by this operation.
     * @param f The f value used by this operation.
     * @return The uniform1f value.
     */
    gl_.Uniform1f(alphaReferenceLocation_, state_.alphaTest ? state_.alphaReference : -1.0f);
    /**
     * @brief Handles uniform1i for this part of NeoBuild.
     * @param clipEnabledLocation_ The clip enabled location_ value used by this operation.
     * @return The uniform1i value.
     */
    gl_.Uniform1i(clipEnabledLocation_, state_.clip ? 1 : 0);
    /**
     * @brief Handles uniform4f for this part of NeoBuild.
     * @param clipPlaneLocation_ The clip plane location_ value used by this operation.
     * @return The uniform4f value.
     */
    gl_.Uniform4f(clipPlaneLocation_, static_cast<float>(clipPlane_[0]),
                  static_cast<float>(clipPlane_[1]), static_cast<float>(clipPlane_[2]),
                  static_cast<float>(clipPlane_[3]));

    /**
     * @brief Handles active texture for this part of NeoBuild.
     * @param GL_TEXTURE0 The gl_texture0 value used by this operation.
     * @return The active texture value.
     */
    gl_.ActiveTexture(GL_TEXTURE0);
    /**
     * @brief Handles bind texture for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @param texture The texture value used by this operation.
     * @return The bind texture value.
     */
    gl_.BindTexture(GL_TEXTURE_2D, state_.texture);
    /**
     * @brief Handles bind sampler for this part of NeoBuild.
     * @param samplers_ The samplers_ value used by this operation.
     * @return The bind sampler value.
     */
    gl_.BindSampler(0, samplers_[static_cast<std::size_t>(state_.sampler)]);
    /**
     * @brief Draws arrays using the supplied position and size.
     * @param GL_TRIANGLES The gl_triangles value used by this operation.
     * @return The draw arrays value.
     */
    gl_.DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(batch_.size()));
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    batch_.clear();
}
