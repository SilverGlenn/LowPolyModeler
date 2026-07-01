#include "gl_core.hpp"
#include <cstdio>
#include <cstddef>

namespace gl {

// Shader
PFNGLCREATESHADERPROC CreateShader;
PFNGLSHADERSOURCEPROC ShaderSource;
PFNGLCOMPILESHADERPROC CompileShader;
PFNGLGETSHADERIVPROC GetShaderiv;
PFNGLGETSHADERINFOLOGPROC GetShaderInfoLog;
PFNGLDELETESHADERPROC DeleteShader;

// Program
PFNGLCREATEPROGRAMPROC CreateProgram;
PFNGLATTACHSHADERPROC AttachShader;
PFNGLLINKPROGRAMPROC LinkProgram;
PFNGLGETPROGRAMIVPROC GetProgramiv;
PFNGLGETPROGRAMINFOLOGPROC GetProgramInfoLog;
PFNGLUSEPROGRAMPROC UseProgram;
PFNGLDELETEPROGRAMPROC DeleteProgram;

// VAO
PFNGLGENVERTEXARRAYSPROC GenVertexArrays;
PFNGLBINDVERTEXARRAYPROC BindVertexArray;
PFNGLDELETEVERTEXARRAYSPROC DeleteVertexArrays;

// Buffer
PFNGLGENBUFFERSPROC GenBuffers;
PFNGLBINDBUFFERPROC BindBuffer;
PFNGLBUFFERDATAPROC BufferData;
PFNGLBUFFERSUBDATAPROC BufferSubData;
PFNGLDELETEBUFFERSPROC DeleteBuffers;

// Vertex attrib
PFNGLVERTEXATTRIBPOINTERPROC VertexAttribPointer;
PFNGLENABLEVERTEXATTRIBARRAYPROC EnableVertexAttribArray;
PFNGLDISABLEVERTEXATTRIBARRAYPROC DisableVertexAttribArray;

// Framebuffer
PFNGLGENFRAMEBUFFERSPROC GenFramebuffers;
PFNGLBINDFRAMEBUFFERPROC BindFramebuffer;
PFNGLDELETEFRAMEBUFFERSPROC DeleteFramebuffers;
PFNGLFRAMEBUFFERTEXTURE2DPROC FramebufferTexture2D;
PFNGLCHECKFRAMEBUFFERSTATUSPROC CheckFramebufferStatus;
PFNGLGENRENDERBUFFERSPROC GenRenderbuffers;
PFNGLBINDRENDERBUFFERPROC BindRenderbuffer;
PFNGLRENDERBUFFERSTORAGEPROC RenderbufferStorage;
PFNGLDELETERENDERBUFFERSPROC DeleteRenderbuffers;
PFNGLFRAMEBUFFERRENDERBUFFERPROC FramebufferRenderbuffer;
PFNGLDRAWBUFFERSPROC DrawBuffers;
PFNGLREADBUFFERPROC ReadBuffer;

// Texture
PFNGLGENTEXTURESPROC GenTextures;
PFNGLBINDTEXTUREPROC BindTexture;
PFNGLTEXIMAGE2DPROC TexImage2D;
PFNGLTEXPARAMETERIPROC TexParameteri;
PFNGLTEXPARAMETERFVPROC TexParameterfv;
PFNGLDELETETEXTURESPROC DeleteTextures;
PFNGLACTIVETEXTUREPROC ActiveTexture;
PFNGLGENERATEMIPMAPPROC GenerateMipmap;

// Draw
PFNGLDRAWARRAYSPROC DrawArrays;
PFNGLDRAWELEMENTSPROC DrawElements;
PFNGLDRAWARRAYSINSTANCEDPROC DrawArraysInstanced;

// Uniform
PFNGLGETUNIFORMLOCATIONPROC GetUniformLocation;
PFNGLUNIFORM1IPROC Uniform1i;
PFNGLUNIFORM1FPROC Uniform1f;
PFNGLUNIFORM2FPROC Uniform2f;
PFNGLUNIFORM3FPROC Uniform3f;
PFNGLUNIFORM3FVPROC Uniform3fv;
PFNGLUNIFORM4FPROC Uniform4f;
PFNGLUNIFORMMATRIX4FVPROC UniformMatrix4fv;
PFNGLUNIFORMMATRIX3FVPROC UniformMatrix3fv;

// State
PFNGLENABLEPROC Enable;
PFNGLDISABLEPROC Disable;
PFNGLBLENDFUNCPROC BlendFunc;
PFNGLBLENDFUNCSEPARATEPROC BlendFuncSeparate;
PFNGLCULLFACEPROC CullFace;
PFNGLFRONTFACEPROC FrontFace;
PFNGLDEPTHFUNCPROC DepthFunc;
PFNGLDEPTHMASKPROC DepthMask;
PFNGLPOLYGONMODEPROC PolygonMode;
PFNGLLINEWIDTHPROC LineWidth;
PFNGLSTENCILFUNCPROC StencilFunc;
PFNGLSTENCILOPPROC StencilOp;
PFNGLSTENCILMASKPROC StencilMask;
PFNGLCOLORMASKPROC ColorMask;
PFNGLDEPTHRANGEPROC DepthRange;

// Clear/Viewport
PFNGLCLEARPROC Clear;
PFNGLCLEARCOLORPROC ClearColor;
PFNGLVIEWPORTPROC Viewport;
PFNGLSCISSORPROC Scissor;

// Misc
PFNGLGETSTRINGPROC GetString;
PFNGLGETINTEGERVPROC GetIntegerv;

namespace {
    bool g_loaded = false;

    template<typename T>
    void loadFunc(T& fn, const char* name) {
        fn = reinterpret_cast<T>(glfwGetProcAddress(name));
        if (!fn) {
            fprintf(stderr, "WARNING: Failed to load GL function: %s\n", name);
        }
    }
}

bool load() {
    if (g_loaded) return true;

    // Shader
    loadFunc(CreateShader, "glCreateShader");
    loadFunc(ShaderSource, "glShaderSource");
    loadFunc(CompileShader, "glCompileShader");
    loadFunc(GetShaderiv, "glGetShaderiv");
    loadFunc(GetShaderInfoLog, "glGetShaderInfoLog");
    loadFunc(DeleteShader, "glDeleteShader");

    // Program
    loadFunc(CreateProgram, "glCreateProgram");
    loadFunc(AttachShader, "glAttachShader");
    loadFunc(LinkProgram, "glLinkProgram");
    loadFunc(GetProgramiv, "glGetProgramiv");
    loadFunc(GetProgramInfoLog, "glGetProgramInfoLog");
    loadFunc(UseProgram, "glUseProgram");
    loadFunc(DeleteProgram, "glDeleteProgram");

    // VAO
    loadFunc(GenVertexArrays, "glGenVertexArrays");
    loadFunc(BindVertexArray, "glBindVertexArray");
    loadFunc(DeleteVertexArrays, "glDeleteVertexArrays");

    // Buffer
    loadFunc(GenBuffers, "glGenBuffers");
    loadFunc(BindBuffer, "glBindBuffer");
    loadFunc(BufferData, "glBufferData");
    loadFunc(BufferSubData, "glBufferSubData");
    loadFunc(DeleteBuffers, "glDeleteBuffers");

    // Vertex attrib
    loadFunc(VertexAttribPointer, "glVertexAttribPointer");
    loadFunc(EnableVertexAttribArray, "glEnableVertexAttribArray");
    loadFunc(DisableVertexAttribArray, "glDisableVertexAttribArray");

    // Framebuffer
    loadFunc(GenFramebuffers, "glGenFramebuffers");
    loadFunc(BindFramebuffer, "glBindFramebuffer");
    loadFunc(DeleteFramebuffers, "glDeleteFramebuffers");
    loadFunc(FramebufferTexture2D, "glFramebufferTexture2D");
    loadFunc(CheckFramebufferStatus, "glCheckFramebufferStatus");
    loadFunc(GenRenderbuffers, "glGenRenderbuffers");
    loadFunc(BindRenderbuffer, "glBindRenderbuffer");
    loadFunc(RenderbufferStorage, "glRenderbufferStorage");
    loadFunc(DeleteRenderbuffers, "glDeleteRenderbuffers");
    loadFunc(FramebufferRenderbuffer, "glFramebufferRenderbuffer");
    loadFunc(DrawBuffers, "glDrawBuffers");
    loadFunc(ReadBuffer, "glReadBuffer");

    // Texture
    loadFunc(GenTextures, "glGenTextures");
    loadFunc(BindTexture, "glBindTexture");
    loadFunc(TexImage2D, "glTexImage2D");
    loadFunc(TexParameteri, "glTexParameteri");
    loadFunc(TexParameterfv, "glTexParameterfv");
    loadFunc(DeleteTextures, "glDeleteTextures");
    loadFunc(ActiveTexture, "glActiveTexture");
    loadFunc(GenerateMipmap, "glGenerateMipmap");

    // Draw
    loadFunc(DrawArrays, "glDrawArrays");
    loadFunc(DrawElements, "glDrawElements");
    loadFunc(DrawArraysInstanced, "glDrawArraysInstanced");

    // Uniform
    loadFunc(GetUniformLocation, "glGetUniformLocation");
    loadFunc(Uniform1i, "glUniform1i");
    loadFunc(Uniform1f, "glUniform1f");
    loadFunc(Uniform2f, "glUniform2f");
    loadFunc(Uniform3f, "glUniform3f");
    loadFunc(Uniform3fv, "glUniform3fv");
    loadFunc(Uniform4f, "glUniform4f");
    loadFunc(UniformMatrix4fv, "glUniformMatrix4fv");
    loadFunc(UniformMatrix3fv, "glUniformMatrix3fv");

    // State
    loadFunc(Enable, "glEnable");
    loadFunc(Disable, "glDisable");
    loadFunc(BlendFunc, "glBlendFunc");
    loadFunc(BlendFuncSeparate, "glBlendFuncSeparate");
    loadFunc(CullFace, "glCullFace");
    loadFunc(FrontFace, "glFrontFace");
    loadFunc(DepthFunc, "glDepthFunc");
    loadFunc(DepthMask, "glDepthMask");
    loadFunc(PolygonMode, "glPolygonMode");
    loadFunc(LineWidth, "glLineWidth");
    loadFunc(StencilFunc, "glStencilFunc");
    loadFunc(StencilOp, "glStencilOp");
    loadFunc(StencilMask, "glStencilMask");
    loadFunc(ColorMask, "glColorMask");
    loadFunc(DepthRange, "glDepthRange");

    // Clear/Viewport
    loadFunc(Clear, "glClear");
    loadFunc(ClearColor, "glClearColor");
    loadFunc(Viewport, "glViewport");
    loadFunc(Scissor, "glScissor");

    // Misc
    loadFunc(GetString, "glGetString");
    loadFunc(GetIntegerv, "glGetIntegerv");

    g_loaded = true;
    return true;
}

bool isLoaded() { return g_loaded; }

} // namespace gl
