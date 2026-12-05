#include "BuildGLCore.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>

static const char *const VertexShaderSource = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in vec4 aColor;
uniform mat4 uMvp;
uniform vec4 uClipPlane;
uniform int uClipEnabled;
out vec2 vTexCoord;
out vec4 vColor;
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
void main()
{
    vec4 color = vColor;
    if (uTextured != 0) color *= texture(uTexture, vTexCoord);
    if (color.a <= uAlphaReference) discard;
    fragColor = color;
}
)";

static std::uint8_t ToByte(float value) noexcept
{
    return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
}

bool BuildGLCore::Initialize(std::string *error)
{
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
        gl_.ShaderSource(shader, 1, &source, nullptr);
        gl_.CompileShader(shader);
        GLint status = 0;
        gl_.GetShaderiv(shader, GL_COMPILE_STATUS, &status);
        if (status != GL_TRUE)
        {
            char log[1024] = {};
            gl_.GetShaderInfoLog(shader, sizeof(log) - 1, nullptr, log);
            if (error) *error = std::string("shader compile failed: ") + log;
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
    gl_.AttachShader(program_, vertexShader);
    gl_.AttachShader(program_, fragmentShader);
    gl_.LinkProgram(program_);
    gl_.DeleteShader(vertexShader);
    gl_.DeleteShader(fragmentShader);
    GLint linked = 0;
    gl_.GetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE)
    {
        char log[1024] = {};
        gl_.GetProgramInfoLog(program_, sizeof(log) - 1, nullptr, log);
        if (error) *error = std::string("shader link failed: ") + log;
        gl_.DeleteProgram(program_);
        program_ = 0;
        return false;
    }

    mvpLocation_ = gl_.GetUniformLocation(program_, "uMvp");
    texturedLocation_ = gl_.GetUniformLocation(program_, "uTextured");
    alphaReferenceLocation_ = gl_.GetUniformLocation(program_, "uAlphaReference");
    clipEnabledLocation_ = gl_.GetUniformLocation(program_, "uClipEnabled");
    clipPlaneLocation_ = gl_.GetUniformLocation(program_, "uClipPlane");
    gl_.UseProgram(program_);
    gl_.Uniform1i(gl_.GetUniformLocation(program_, "uTexture"), 0);

    gl_.GenVertexArrays(1, &vertexArray_);
    gl_.GenBuffers(1, &vertexBuffer_);
    gl_.BindVertexArray(vertexArray_);
    gl_.BindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    gl_.EnableVertexAttribArray(0);
    gl_.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex3),
                            reinterpret_cast<const void *>(offsetof(Vertex3, x)));
    gl_.EnableVertexAttribArray(1);
    gl_.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex3),
                            reinterpret_cast<const void *>(offsetof(Vertex3, u)));
    gl_.EnableVertexAttribArray(2);
    gl_.VertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex3),
                            reinterpret_cast<const void *>(offsetof(Vertex3, color)));

    gl_.GenSamplers(static_cast<GLsizei>(samplers_.size()), samplers_.data());
    const GLenum filters[4] = { GL_NEAREST, GL_LINEAR, GL_LINEAR, GL_NEAREST };
    const GLenum wraps[4] = { GL_REPEAT, GL_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
    for (std::size_t index = 0; index < samplers_.size(); ++index)
    {
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_MIN_FILTER, static_cast<GLint>(filters[index]));
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_MAG_FILTER, static_cast<GLint>(filters[index]));
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_WRAP_S, static_cast<GLint>(wraps[index]));
        gl_.SamplerParameteri(samplers_[index], GL_TEXTURE_WRAP_T, static_cast<GLint>(wraps[index]));
    }

    gl_.Enable(GL_CLIP_DISTANCE0);
    batch_.reserve(batchLimit_ + 6u);
    ready_ = true;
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
        gl_.DeleteSamplers(static_cast<GLsizei>(samplers_.size()), samplers_.data());
    }
    program_ = 0;
    vertexBuffer_ = 0;
    vertexArray_ = 0;
    samplers_ = {};
    ready_ = false;
    batch_.clear();
    primitive_.clear();
    stateStack_.clear();
    modelViewStack_.clear();
    projectionStack_.clear();
    modelView_ = Identity();
    projection_ = Identity();
    state_ = DrawState{};
}

void BuildGLCore::ResetState()
{
    batch_.clear();
    state_ = DrawState{};
    stateStack_.clear();
    gl_.Enable(GL_CLIP_DISTANCE0);
    gl_.Disable(GL_DEPTH_TEST);
    gl_.DepthMask(GL_TRUE);
    gl_.DepthFunc(GL_LESS);
    gl_.Disable(GL_BLEND);
    gl_.BlendFunc(GL_ONE, GL_ZERO);
    gl_.Disable(GL_SCISSOR_TEST);
    gl_.Disable(GL_CULL_FACE);
    gl_.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
}

BuildGLCore::Matrix BuildGLCore::Identity() noexcept
{
    Matrix matrix{};
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0;
    return matrix;
}

BuildGLCore::Matrix &BuildGLCore::CurrentMatrix() noexcept
{
    return matrixMode_ == BGL_PROJECTION ? projection_ : modelView_;
}

const BuildGLCore::Matrix &BuildGLCore::CurrentMatrix(GLenum mode) const noexcept
{
    return mode == BGL_PROJECTION_MATRIX ? projection_ : modelView_;
}

void BuildGLCore::Multiply(const Matrix &right)
{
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
    FlushBatch();
    CurrentMatrix() = Identity();
}

void BuildGLCore::PushMatrix()
{
    if (matrixMode_ == BGL_PROJECTION) projectionStack_.push_back(projection_);
    else modelViewStack_.push_back(modelView_);
}

void BuildGLCore::PopMatrix()
{
    FlushBatch();
    if (matrixMode_ == BGL_PROJECTION)
    {
        if (projectionStack_.empty()) return;
        projection_ = projectionStack_.back();
        projectionStack_.pop_back();
    }
    else
    {
        if (modelViewStack_.empty()) return;
        modelView_ = modelViewStack_.back();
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
    Multiply(m);
}

void BuildGLCore::Translated(double x, double y, double z)
{
    Matrix m = Identity();
    m[12] = x;
    m[13] = y;
    m[14] = z;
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
    else gl_.Disable(capability);
}

void BuildGLCore::ApplyDrawState(const DrawState &target)
{
    if (target.depthTest != state_.depthTest) ApplyCapability(GL_DEPTH_TEST, target.depthTest);
    if (target.depthMask != state_.depthMask) gl_.DepthMask(target.depthMask ? GL_TRUE : GL_FALSE);
    if (target.depthFunction != state_.depthFunction) gl_.DepthFunc(target.depthFunction);
    if (target.blend != state_.blend) ApplyCapability(GL_BLEND, target.blend);
    if (target.blendSource != state_.blendSource || target.blendDestination != state_.blendDestination)
        gl_.BlendFunc(target.blendSource, target.blendDestination);
    if (target.scissor != state_.scissor) ApplyCapability(GL_SCISSOR_TEST, target.scissor);
    if (target.cullFace != state_.cullFace) ApplyCapability(GL_CULL_FACE, target.cullFace);
    state_ = target;
}

void BuildGLCore::PushState()
{
    FlushBatch();
    stateStack_.push_back(state_);
}

void BuildGLCore::PopState()
{
    FlushBatch();
    if (stateStack_.empty()) return;
    const DrawState target = stateStack_.back();
    stateStack_.pop_back();
    ApplyDrawState(target);
}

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
    FlushBatch();
    ApplyDrawState(target);
}

void BuildGLCore::Enable(GLenum capability)
{
    SetCapability(capability, true);
}

void BuildGLCore::Disable(GLenum capability)
{
    SetCapability(capability, false);
}

void BuildGLCore::AlphaFunc(GLenum, GLfloat reference)
{
    if (state_.alphaReference == reference) return;
    FlushBatch();
    state_.alphaReference = reference;
}

void BuildGLCore::ClipPlane(GLenum, const GLdouble *equation)
{
    FlushBatch();
    std::copy(equation, equation + 4, clipPlane_.begin());
}

void BuildGLCore::DepthMask(GLboolean enabled)
{
    DrawState target = state_;
    target.depthMask = enabled != GL_FALSE;
    if (target.depthMask == state_.depthMask) return;
    FlushBatch();
    ApplyDrawState(target);
}

void BuildGLCore::DepthFunc(GLenum function)
{
    if (function == state_.depthFunction) return;
    FlushBatch();
    gl_.DepthFunc(function);
    state_.depthFunction = function;
}

void BuildGLCore::BlendFunc(GLenum source, GLenum destination)
{
    if (source == state_.blendSource && destination == state_.blendDestination) return;
    FlushBatch();
    gl_.BlendFunc(source, destination);
    state_.blendSource = source;
    state_.blendDestination = destination;
}

void BuildGLCore::Viewport(GLint x, GLint y, GLsizei width, GLsizei height)
{
    FlushBatch();
    gl_.Viewport(x, y, width, height);
}

void BuildGLCore::ClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
    gl_.ClearColor(r, g, b, a);
}

void BuildGLCore::Clear(GLbitfield mask)
{
    FlushBatch();
    // The depth buffer can only be cleared while depth writes are enabled.
    if ((mask & GL_DEPTH_BUFFER_BIT) != 0 && !state_.depthMask) gl_.DepthMask(GL_TRUE);
    gl_.Clear(mask);
    if ((mask & GL_DEPTH_BUFFER_BIT) != 0 && !state_.depthMask) gl_.DepthMask(GL_FALSE);
}

void BuildGLCore::Scissor(GLint x, GLint y, GLsizei width, GLsizei height)
{
    FlushBatch();
    gl_.Scissor(x, y, width, height);
}

void BuildGLCore::LineWidth(GLfloat width)
{
    (void)width;
}

void BuildGLCore::GenTextures(GLsizei count, GLuint *textures)
{
    gl_.GenTextures(count, textures);
}

void BuildGLCore::DeleteTextures(GLsizei count, const GLuint *textures)
{
    FlushBatch();
    for (GLsizei index = 0; index < count; ++index)
        if (textures[index] == state_.texture) state_.texture = 0;
    gl_.DeleteTextures(count, textures);
}

void BuildGLCore::BindTexture(GLenum, GLuint texture)
{
    if (texture == state_.texture) return;
    FlushBatch();
    state_.texture = texture;
}

void BuildGLCore::SetSampler(Sampler sampler)
{
    if (sampler == state_.sampler) return;
    FlushBatch();
    state_.sampler = sampler;
}

void BuildGLCore::TexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width,
                             GLsizei height, GLint border, GLenum format, GLenum type,
                             const void *pixels)
{
    FlushBatch();
    gl_.ActiveTexture(GL_TEXTURE0);
    gl_.BindTexture(target, state_.texture);
    gl_.TexImage2D(target, level, internalFormat, width, height, border, format, type, pixels);
}

void BuildGLCore::PixelStorei(GLenum name, GLint value)
{
    gl_.PixelStorei(name, value);
}

void BuildGLCore::CopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                                    GLint x, GLint y, GLsizei width, GLsizei height)
{
    FlushBatch();
    gl_.ActiveTexture(GL_TEXTURE0);
    gl_.BindTexture(target, state_.texture);
    gl_.CopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height);
}

void BuildGLCore::ReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format,
                             GLenum type, void *pixels)
{
    FlushBatch();
    gl_.ReadPixels(x, y, width, height, format, type, pixels);
}

GLenum BuildGLCore::GetError()
{
    FlushBatch();
    return gl_.GetError();
}

const GLubyte *BuildGLCore::GetString(GLenum name)
{
    return gl_.GetString ? gl_.GetString(name) : nullptr;
}

void BuildGLCore::Flush()
{
    FlushBatch();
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
    primitive_.clear();
    primitiveMode_ = mode;
}

void BuildGLCore::Vertex(float x, float y, float z)
{
    if (drawStatisticsEnabled_)
    {
        const double position[4] = { x, y, z, 1.0 };
        double eye[4] = {};
        double clip[4] = {};
        for (std::size_t row = 0; row < 4; ++row)
            for (std::size_t column = 0; column < 4; ++column)
                eye[row] += modelView_[column * 4 + row] * position[column];
        for (std::size_t row = 0; row < 4; ++row)
            for (std::size_t column = 0; column < 4; ++column)
                clip[row] += projection_[column * 4 + row] * eye[column];

        ++drawStatistics_.submittedVertices;
        if (clip[3] > 0.0 && clip[0] >= -clip[3] && clip[0] <= clip[3] &&
            clip[1] >= -clip[3] && clip[1] <= clip[3] &&
            clip[2] >= -clip[3] && clip[2] <= clip[3])
            ++drawStatistics_.verticesInsideClip;
    }

    Vertex3 vertex{ x, y, z, u_, v_, { color_[0], color_[1], color_[2], color_[3] } };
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
            batch_.push_back(p[base]);
            batch_.push_back(p[base + 1]);
            batch_.push_back(p[base + 2]);
            batch_.push_back(p[base]);
            batch_.push_back(p[base + 2]);
            batch_.push_back(p[base + 3]);
        }
        break;
    case GL_TRIANGLES:
        batch_.insert(batch_.end(), p.begin(), p.begin() + static_cast<std::ptrdiff_t>(p.size() / 3 * 3));
        break;
    case GL_TRIANGLE_FAN:
        for (std::size_t index = 1; index + 1 < p.size(); ++index)
        {
            batch_.push_back(p[0]);
            batch_.push_back(p[index]);
            batch_.push_back(p[index + 1]);
        }
        break;
    case GL_TRIANGLE_STRIP:
        for (std::size_t index = 0; index + 2 < p.size(); ++index)
        {
            // Every second triangle is flipped so all keep the same winding.
            if ((index & 1u) == 0)
            {
                batch_.push_back(p[index]);
                batch_.push_back(p[index + 1]);
            }
            else
            {
                batch_.push_back(p[index + 1]);
                batch_.push_back(p[index]);
            }
            batch_.push_back(p[index + 2]);
        }
        break;
    default:
        break;
    }
    primitive_.clear();
    if (batch_.size() >= batchLimit_) FlushBatch();
}

void BuildGLCore::FlushBatch()
{
    if (batch_.empty() || !ready_) return;

    gl_.UseProgram(program_);
    gl_.BindVertexArray(vertexArray_);
    gl_.BindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    gl_.BufferData(GL_ARRAY_BUFFER,
                   static_cast<GLsizeiptr>(batch_.size() * sizeof(Vertex3)),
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
    gl_.UniformMatrix4fv(mvpLocation_, 1, GL_FALSE, mvp);
    gl_.Uniform1i(texturedLocation_, state_.textured ? 1 : 0);
    gl_.Uniform1f(alphaReferenceLocation_, state_.alphaTest ? state_.alphaReference : -1.0f);
    gl_.Uniform1i(clipEnabledLocation_, state_.clip ? 1 : 0);
    gl_.Uniform4f(clipPlaneLocation_, static_cast<float>(clipPlane_[0]),
                  static_cast<float>(clipPlane_[1]), static_cast<float>(clipPlane_[2]),
                  static_cast<float>(clipPlane_[3]));

    gl_.ActiveTexture(GL_TEXTURE0);
    gl_.BindTexture(GL_TEXTURE_2D, state_.texture);
    gl_.BindSampler(0, samplers_[static_cast<std::size_t>(state_.sampler)]);
    gl_.DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(batch_.size()));
    if (drawStatisticsEnabled_)
    {
        ++drawStatistics_.drawCalls;
        drawStatistics_.drawnVertices += batch_.size();
    }
    batch_.clear();
}
