// glinspector.h - inspector del estado de opengl (la fsm) + buffers, texturas y programas
// header-only, c++17, usa dear imgui
//
// uso:
//   #include <GL/glew.h>    // o glad, lo que uses. va primero
//   #include <imgui.h>
//   #include "glinspector.h"
//
//   glinspector::Inspector inspector;   // una vez
//
//   // cada frame, despues de dibujar la escena y antes de ImGui::NewFrame():
//   inspector.capture();
//   // y adentro del frame de imgui:
//   inspector.drawUI();
//
// capture() solo lee. si tiene que bindear algo para consultarlo lo restaura despues.
// los errores de gl que tire tu app se vacian y aparecen en la pestaña errors.
// necesita contexto gl 3.3+ si o si  !!x
#pragma once

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include <imgui.h>

#if !defined(GL_VERSION_3_3)
#error "glinspector.h: incluir glew/glad antes que este header"
#endif

// el flag de borde de los child cambio de nombre en imgui 1.91.1
#if defined(IMGUI_VERSION_NUM) && IMGUI_VERSION_NUM >= 19110
    #define GLI_CHILD_BORDER ImGuiChildFlags_Borders
#else
    #define GLI_CHILD_BORDER ImGuiChildFlags_Border
#endif

namespace glinspector {

// ----------------------------------------------------------------------------
//  tablas enum -> string
// ----------------------------------------------------------------------------
struct EnumName {
    unsigned    value;
    const char* name;
};

#define GLI_E(x) { (unsigned)(x), #x }

inline const EnumName kBlendFactors[] = {
    GLI_E(GL_ZERO), GLI_E(GL_ONE),
    GLI_E(GL_SRC_COLOR), GLI_E(GL_ONE_MINUS_SRC_COLOR),
    GLI_E(GL_DST_COLOR), GLI_E(GL_ONE_MINUS_DST_COLOR),
    GLI_E(GL_SRC_ALPHA), GLI_E(GL_ONE_MINUS_SRC_ALPHA),
    GLI_E(GL_DST_ALPHA), GLI_E(GL_ONE_MINUS_DST_ALPHA),
    GLI_E(GL_CONSTANT_COLOR), GLI_E(GL_ONE_MINUS_CONSTANT_COLOR),
    GLI_E(GL_CONSTANT_ALPHA), GLI_E(GL_ONE_MINUS_CONSTANT_ALPHA),
    GLI_E(GL_SRC_ALPHA_SATURATE),
};

inline const EnumName kBlendEq[] = {
    GLI_E(GL_FUNC_ADD), GLI_E(GL_FUNC_SUBTRACT), GLI_E(GL_FUNC_REVERSE_SUBTRACT),
    GLI_E(GL_MIN), GLI_E(GL_MAX),
};

inline const EnumName kCompare[] = {
    GLI_E(GL_NEVER), GLI_E(GL_LESS), GLI_E(GL_EQUAL), GLI_E(GL_LEQUAL),
    GLI_E(GL_GREATER), GLI_E(GL_NOTEQUAL), GLI_E(GL_GEQUAL), GLI_E(GL_ALWAYS),
};

inline const EnumName kFaces[] = {
    GLI_E(GL_FRONT), GLI_E(GL_BACK), GLI_E(GL_FRONT_AND_BACK), GLI_E(GL_CW), GLI_E(GL_CCW),
};

inline const EnumName kPolyMode[] = {
    GLI_E(GL_POINT), GLI_E(GL_LINE), GLI_E(GL_FILL),
};

inline const EnumName kStencilOp[] = {
    GLI_E(GL_KEEP), GLI_E(GL_ZERO), GLI_E(GL_REPLACE), GLI_E(GL_INCR),
    GLI_E(GL_DECR), GLI_E(GL_INVERT), GLI_E(GL_INCR_WRAP), GLI_E(GL_DECR_WRAP),
};

inline const EnumName kUsage[] = {
    GLI_E(GL_STREAM_DRAW),  GLI_E(GL_STREAM_READ),  GLI_E(GL_STREAM_COPY),
    GLI_E(GL_STATIC_DRAW),  GLI_E(GL_STATIC_READ),  GLI_E(GL_STATIC_COPY),
    GLI_E(GL_DYNAMIC_DRAW), GLI_E(GL_DYNAMIC_READ), GLI_E(GL_DYNAMIC_COPY),
};

inline const EnumName kTypes[] = {
    GLI_E(GL_BYTE), GLI_E(GL_UNSIGNED_BYTE), GLI_E(GL_SHORT), GLI_E(GL_UNSIGNED_SHORT),
    GLI_E(GL_INT), GLI_E(GL_UNSIGNED_INT), GLI_E(GL_FLOAT), GLI_E(GL_DOUBLE), GLI_E(GL_HALF_FLOAT),
    GLI_E(GL_INT_2_10_10_10_REV), GLI_E(GL_UNSIGNED_INT_2_10_10_10_REV),
    GLI_E(GL_FLOAT_VEC2), GLI_E(GL_FLOAT_VEC3), GLI_E(GL_FLOAT_VEC4),
    GLI_E(GL_INT_VEC2), GLI_E(GL_INT_VEC3), GLI_E(GL_INT_VEC4),
    GLI_E(GL_UNSIGNED_INT_VEC2), GLI_E(GL_UNSIGNED_INT_VEC3), GLI_E(GL_UNSIGNED_INT_VEC4),
    GLI_E(GL_BOOL), GLI_E(GL_BOOL_VEC2), GLI_E(GL_BOOL_VEC3), GLI_E(GL_BOOL_VEC4),
    GLI_E(GL_FLOAT_MAT2), GLI_E(GL_FLOAT_MAT3), GLI_E(GL_FLOAT_MAT4),
    GLI_E(GL_SAMPLER_1D), GLI_E(GL_SAMPLER_2D), GLI_E(GL_SAMPLER_3D), GLI_E(GL_SAMPLER_CUBE),
    GLI_E(GL_SAMPLER_2D_SHADOW), GLI_E(GL_SAMPLER_2D_ARRAY),
    GLI_E(GL_INT_SAMPLER_2D), GLI_E(GL_UNSIGNED_INT_SAMPLER_2D),
};

inline const EnumName kFormats[] = {
    GLI_E(GL_RED), GLI_E(GL_RG), GLI_E(GL_RGB), GLI_E(GL_RGBA),
    GLI_E(GL_R8), GLI_E(GL_RG8), GLI_E(GL_RGB8), GLI_E(GL_RGBA8),
    GLI_E(GL_SRGB8), GLI_E(GL_SRGB8_ALPHA8),
    GLI_E(GL_R16), GLI_E(GL_RGBA16),
    GLI_E(GL_R16F), GLI_E(GL_RG16F), GLI_E(GL_RGB16F), GLI_E(GL_RGBA16F),
    GLI_E(GL_R32F), GLI_E(GL_RG32F), GLI_E(GL_RGB32F), GLI_E(GL_RGBA32F),
    GLI_E(GL_R11F_G11F_B10F), GLI_E(GL_RGB10_A2),
    GLI_E(GL_DEPTH_COMPONENT), GLI_E(GL_DEPTH_COMPONENT16), GLI_E(GL_DEPTH_COMPONENT24),
    GLI_E(GL_DEPTH_COMPONENT32F), GLI_E(GL_DEPTH24_STENCIL8), GLI_E(GL_DEPTH32F_STENCIL8),
};

inline const EnumName kFilters[] = {
    GLI_E(GL_NEAREST), GLI_E(GL_LINEAR),
    GLI_E(GL_NEAREST_MIPMAP_NEAREST), GLI_E(GL_LINEAR_MIPMAP_NEAREST),
    GLI_E(GL_NEAREST_MIPMAP_LINEAR), GLI_E(GL_LINEAR_MIPMAP_LINEAR),
};

inline const EnumName kWrap[] = {
    GLI_E(GL_REPEAT), GLI_E(GL_MIRRORED_REPEAT), GLI_E(GL_CLAMP_TO_EDGE), GLI_E(GL_CLAMP_TO_BORDER),
};

inline const EnumName kFbStatus[] = {
    GLI_E(GL_FRAMEBUFFER_COMPLETE), GLI_E(GL_FRAMEBUFFER_UNDEFINED),
    GLI_E(GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT), GLI_E(GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT),
    GLI_E(GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER), GLI_E(GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER),
    GLI_E(GL_FRAMEBUFFER_UNSUPPORTED), GLI_E(GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE),
    GLI_E(GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS),
};

inline const EnumName kGlErrors[] = {
    GLI_E(GL_INVALID_ENUM), GLI_E(GL_INVALID_VALUE), GLI_E(GL_INVALID_OPERATION),
    GLI_E(GL_INVALID_FRAMEBUFFER_OPERATION), GLI_E(GL_OUT_OF_MEMORY),
};

inline const EnumName kCaps[] = {
    GLI_E(GL_BLEND), GLI_E(GL_COLOR_LOGIC_OP), GLI_E(GL_CULL_FACE), GLI_E(GL_DEPTH_CLAMP),
    GLI_E(GL_DEPTH_TEST), GLI_E(GL_DITHER), GLI_E(GL_FRAMEBUFFER_SRGB), GLI_E(GL_LINE_SMOOTH),
    GLI_E(GL_MULTISAMPLE), GLI_E(GL_POLYGON_OFFSET_FILL), GLI_E(GL_POLYGON_OFFSET_LINE),
    GLI_E(GL_POLYGON_OFFSET_POINT), GLI_E(GL_POLYGON_SMOOTH), GLI_E(GL_PRIMITIVE_RESTART),
    GLI_E(GL_PROGRAM_POINT_SIZE), GLI_E(GL_RASTERIZER_DISCARD), GLI_E(GL_SAMPLE_ALPHA_TO_COVERAGE),
    GLI_E(GL_SAMPLE_COVERAGE), GLI_E(GL_SCISSOR_TEST), GLI_E(GL_STENCIL_TEST),
    GLI_E(GL_TEXTURE_CUBE_MAP_SEAMLESS),
};

#undef GLI_E

// ----------------------------------------------------------------------------
//  helpers chicos
// ----------------------------------------------------------------------------
template <size_t N>
inline std::string enumStr(const EnumName (&table)[N], unsigned v) {
    for (const EnumName& e : table)
        if (e.value == v) return e.name;
    char b[32];
    std::snprintf(b, sizeof b, "0x%04X", v);
    return b;
}

// saca el prefijo "GL_" para las tablas donde ya se entiende
inline std::string stripGl(std::string s) {
    if (s.compare(0, 3, "GL_") == 0) s.erase(0, 3);
    return s;
}

inline std::string fmt(const char* f, ...) {
    char b[768];
    va_list a;
    va_start(a, f);
    std::vsnprintf(b, sizeof b, f, a);
    va_end(a);
    return b;
}

inline std::string vec4Str(const GLfloat* v) {
    return fmt("%.3f, %.3f, %.3f, %.3f", v[0], v[1], v[2], v[3]);
}

inline std::string rectStr(const GLint* r) {
    return fmt("x=%d y=%d  %d x %d", r[0], r[1], r[2], r[3]);
}

inline std::string join(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string out;
    for (size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}

inline GLint   geti(GLenum p) { GLint v = 0;     glGetIntegerv(p, &v); return v; }
inline GLfloat getf(GLenum p) { GLfloat v = 0;   glGetFloatv(p, &v);   return v; }
inline bool    getb(GLenum p) { GLboolean v = 0; glGetBooleanv(p, &v); return v != 0; }

// tipo de uniform -> cantidad de componentes, largo de fila (para matrices) y tipo escalar
// kind: 'f' float, 'i' int, 'u' uint
struct TypeInfo {
    unsigned type;
    int      comps;
    int      row;
    char     kind;
};

inline const TypeInfo kTypeInfo[] = {
    { GL_FLOAT, 1, 1, 'f' }, { GL_FLOAT_VEC2, 2, 2, 'f' }, { GL_FLOAT_VEC3, 3, 3, 'f' }, { GL_FLOAT_VEC4, 4, 4, 'f' },
    { GL_INT, 1, 1, 'i' },   { GL_INT_VEC2, 2, 2, 'i' },   { GL_INT_VEC3, 3, 3, 'i' },   { GL_INT_VEC4, 4, 4, 'i' },
    { GL_UNSIGNED_INT, 1, 1, 'u' }, { GL_UNSIGNED_INT_VEC2, 2, 2, 'u' },
    { GL_UNSIGNED_INT_VEC3, 3, 3, 'u' }, { GL_UNSIGNED_INT_VEC4, 4, 4, 'u' },
    { GL_BOOL, 1, 1, 'i' },  { GL_BOOL_VEC2, 2, 2, 'i' },  { GL_BOOL_VEC3, 3, 3, 'i' },  { GL_BOOL_VEC4, 4, 4, 'i' },
    { GL_FLOAT_MAT2, 4, 2, 'f' }, { GL_FLOAT_MAT3, 9, 3, 'f' }, { GL_FLOAT_MAT4, 16, 4, 'f' },
    { GL_SAMPLER_1D, 1, 1, 'i' }, { GL_SAMPLER_2D, 1, 1, 'i' }, { GL_SAMPLER_3D, 1, 1, 'i' },
    { GL_SAMPLER_CUBE, 1, 1, 'i' }, { GL_SAMPLER_2D_SHADOW, 1, 1, 'i' }, { GL_SAMPLER_2D_ARRAY, 1, 1, 'i' },
    { GL_INT_SAMPLER_2D, 1, 1, 'i' }, { GL_UNSIGNED_INT_SAMPLER_2D, 1, 1, 'i' },
};

inline const TypeInfo* findTypeInfo(unsigned type) {
    for (const TypeInfo& t : kTypeInfo)
        if (t.type == type) return &t;
    return nullptr;
}

// ----------------------------------------------------------------------------
//  inspector
// ----------------------------------------------------------------------------
class Inspector {
public:
    struct Config {
        int   maxBufferId  = 512;       // nombres de buffer que se prueban con glIsBuffer (1..N)
        int   maxTextureId = 512;       // idem glIsTexture
        int   maxProgramId = 256;       // idem glIsProgram
        int   maxReadBytes = 1 << 16;   // tope de bytes que se leen del buffer elegido por captura
        float flashSeconds = 1.0f;      // cuanto tiempo queda resaltado un valor que cambio
    } cfg;

    // una vez por frame, con el estado de la escena todavia vivo
    void capture() {
        if (paused_) return;
        if (++frame_ % (unsigned long long)std::max(1, updateEvery_) != 0) return;

        now_ = ImGui::GetTime();
        readGlInfoOnce();

        drainErrors(true);              // errores que tiro la app
        entries_.clear();
        boundBy_.clear();
        texUse_.clear();
        changes_ = 0;

        captureViewportAndClear();
        captureRasterState();
        captureBindings();
        captureVertexAttribs();
        captureFramebuffer();
        captureBuffers();
        captureTextures();
        capturePrograms();

        drainErrors(false);             // errores de nuestras propias consultas: se tiran

        hist_[histPos_++ % kHist] = (float)changes_;
    }

    // adentro de tu frame de imgui
    void drawUI(bool* open = nullptr) {
        ImGui::SetNextWindowSize(ImVec2(640, 780), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("OpenGL Inspector", open)) {
            ImGui::End();
            return;
        }

        drawHeader();

        if (ImGui::BeginTabBar("##gli_tabs")) {
            tab("State",    0, [&] { uiState(); });
            tab("Buffers",  1, [&] { uiBuffers(); });
            tab("Textures", 2, [&] { uiTextures(); });
            tab("Programs", 3, [&] { uiPrograms(); });
            tab(fmt("Errors (%d)###errtab", (int)errors_.size()).c_str(), 4, [&] { uiErrors(); });
            ImGui::EndTabBar();
        }
        forceTab_ = -1;

        ImGui::End();
    }

    // salta directo al contenido de un buffer (cambia a la pestaña buffers)
    void selectBuffer(GLuint id) {
        selBuffer_ = id;
        bufDirty_  = true;
        forceTab_  = 1;
    }

    // volcado en texto de todo lo capturado (es lo que copia "copy snapshot")
    std::string snapshotText() const {
        std::string s = glVendor_ + "\n" + glRenderer_ + "\n" + glVersion_ + "\n";

        std::string cat;
        for (const Entry& e : entries_) {
            if (e.cat != cat) {
                cat = e.cat;
                s += "\n[" + cat + "]\n";
            }
            s += "  " + e.name + " = " + e.val + "\n";
        }

        s += "\n[Buffers]\n";
        for (const BufferInfo& b : buffers_) {
            s += fmt("  #%u  %lld bytes  %s  mapped=%d  bound: %s\n", b.id, (long long)b.size,
                     enumStr(kUsage, b.usage).c_str(), b.mapped, b.boundAs.c_str());
        }

        s += "\n[Textures]\n";
        for (const TexInfo& t : textures_) {
            s += fmt("  #%u  %s  %dx%dx%d  %s  %s\n", t.id, t.targetName.c_str(), t.w, t.h, t.d,
                     enumStr(kFormats, t.internalFormat).c_str(), t.usedBy.c_str());
        }

        s += "\n[Programs]\n";
        for (const ProgInfo& p : programs_) {
            s += fmt("  #%u  linked=%d  uniforms=%d  attribs=%d%s\n", p.id, p.linked,
                     p.nUniforms, p.nAttribs, p.inUse ? "  (IN USE)" : "");
        }

        if (!uniforms_.empty()) {
            s += fmt("\n[Uniforms of program #%u]\n", selProgram_);
            for (const UniformInfo& u : uniforms_)
                s += "  " + u.name + " (" + u.type + ") = " + u.value + "\n";
        }
        return s;
    }

private:
    // ------------------------------------------------------------- datos ---
    static constexpr double kNever = -1e9;      // "nunca cambio"
    static constexpr int    kHist  = 120;

    struct Entry {
        std::string cat, name, val;
        double changedAt;
    };

    struct Tracked {
        std::string val;
        double      changedAt;
    };

    struct BufferInfo {
        GLuint      id = 0;
        GLint64     size = 0;
        GLint       usage = 0, mapped = 0;
        std::string boundAs;
    };

    struct TexInfo {
        GLuint      id = 0;
        GLenum      target = 0;
        std::string targetName;
        GLint       w = 0, h = 0, d = 0, internalFormat = 0;
        GLint       minFilter = 0, magFilter = 0, wrapS = 0, wrapT = 0;
        std::string usedBy;
    };

    struct ProgInfo {
        GLuint id = 0;
        GLint  linked = 0, validated = 0, nUniforms = 0, nAttribs = 0, nShaders = 0;
        bool   inUse = false;
    };

    struct UniformInfo {
        std::string name, type, value;
        GLint       size = 0, loc = -1;
        double      changedAt = kNever;
    };

    struct BlockInfo {
        std::string name;
        GLint       binding = 0, dataSize = 0, buffer = 0;
    };

    struct ErrorRec {
        std::string        msg;
        int                count;
        unsigned long long firstFrame;
    };

    // formatos del visor de buffers
    enum BufFmt { kHex, kF32, kI32, kU32, kU16, kU8 };
    struct BufFmtInfo { const char* name; int elemSize; int perRow; };
    static constexpr BufFmtInfo kBufFmts[] = {
        { "Hex + ASCII", 1, 16 }, { "float32", 4, 4 }, { "int32", 4, 4 },
        { "uint32", 4, 4 },       { "uint16", 2, 8 }, { "uint8", 1, 16 },
    };

    std::vector<Entry>      entries_;
    std::vector<BufferInfo> buffers_;
    std::vector<TexInfo>    textures_;
    std::vector<ProgInfo>   programs_;
    std::vector<UniformInfo> uniforms_;
    std::vector<BlockInfo>  blocks_;
    std::vector<ErrorRec>   errors_;

    std::unordered_map<std::string, Tracked>                tracked_;   // clave -> ultimo valor + cuando cambio
    std::unordered_map<GLuint, std::vector<std::string>>    boundBy_;   // buffer -> donde esta bindeado
    std::unordered_map<GLuint, std::vector<std::string>>    texUse_;    // textura -> donde se usa

    std::string glVersion_, glRenderer_, glVendor_;
    bool   paused_ = false;
    int    updateEvery_ = 1;
    unsigned long long frame_ = 0;
    double now_ = 0;
    int    changes_ = 0;
    float  hist_[kHist] = {};
    unsigned long long histPos_ = 0;
    int    forceTab_ = -1;

    ImGuiTextFilter filter_;
    bool   onlyChanged_ = false;

    // visor de buffers
    GLuint  selBuffer_ = 0;
    int     bufOffset_ = 0, bufBytes_ = 256, bufFormat_ = kF32;
    bool    bufLive_ = true, bufDirty_ = true;
    std::vector<uint8_t> bufData_;
    std::vector<double>  bufChanged_;           // por byte: cuando cambio por ultima vez
    GLuint  bufShownId_ = 0;
    GLint64 bufShownOff_ = 0;
    std::string bufStatus_;

    // visor de programas
    GLuint selProgram_ = 0;

    // ----------------------------------------------------------- helpers ---
    void readGlInfoOnce() {
        if (!glVersion_.empty()) return;
        auto str = [](GLenum e) {
            const GLubyte* p = glGetString(e);
            return std::string(p ? (const char*)p : "?");
        };
        glVersion_  = str(GL_VERSION);
        glRenderer_ = str(GL_RENDERER);
        glVendor_   = str(GL_VENDOR);
    }

    // guarda el valor y devuelve cuando cambio por ultima vez
    double track(const std::string& key, const std::string& val) {
        auto it = tracked_.find(key);
        if (it == tracked_.end()) {
            tracked_[key] = { val, kNever };
            return kNever;
        }
        if (it->second.val != val) {
            it->second.val = val;
            it->second.changedAt = now_;
            ++changes_;
        }
        return it->second.changedAt;
    }

    void add(const char* cat, const std::string& name, const std::string& val) {
        double at = track(std::string(cat) + "/" + name, val);
        entries_.push_back({ cat, name, val, at });
    }

    void drainErrors(bool record) {
        for (int i = 0; i < 32; ++i) {
            GLenum e = glGetError();
            if (e == GL_NO_ERROR) break;
            if (!record) continue;

            std::string m = enumStr(kGlErrors, e);
            if (!errors_.empty() && errors_.back().msg == m) ++errors_.back().count;
            else errors_.push_back({ m, 1, frame_ });

            if (errors_.size() > 200) errors_.erase(errors_.begin());
        }
    }

    static std::string bufRef(GLint id)  { return id ? fmt("buffer #%d", id) : "0 (none)"; }
    static std::string boolStr(bool b)   { return b ? "true" : "false"; }

    void noteBuffer(GLint id, const std::string& where) {
        if (id > 0) boundBy_[(GLuint)id].push_back(where);
    }

    template <class Map>
    static std::string usageOf(const Map& m, GLuint id) {
        auto it = m.find(id);
        return it == m.end() ? std::string() : join(it->second);
    }

    // ----------------------------------------------------------- captura ---
    void captureViewportAndClear() {
        GLint   i4[4];
        GLfloat f4[4], f2[2];
        GLboolean b4[4];
        const char* C;

        C = "Viewport & Scissor";
        glGetIntegerv(GL_VIEWPORT, i4);    add(C, "Viewport", rectStr(i4));
        glGetIntegerv(GL_SCISSOR_BOX, i4); add(C, "Scissor box", rectStr(i4));
        glGetFloatv(GL_DEPTH_RANGE, f2);   add(C, "Depth range", fmt("%.3f .. %.3f", f2[0], f2[1]));

        C = "Clear values & masks";
        glGetFloatv(GL_COLOR_CLEAR_VALUE, f4);
        add(C, "Clear color", vec4Str(f4));
        add(C, "Clear depth", fmt("%.3f", getf(GL_DEPTH_CLEAR_VALUE)));
        add(C, "Clear stencil", fmt("%d", geti(GL_STENCIL_CLEAR_VALUE)));
        glGetBooleanv(GL_COLOR_WRITEMASK, b4);
        add(C, "Color write mask", fmt("%c%c%c%c", b4[0] ? 'R' : '-', b4[1] ? 'G' : '-',
                                                   b4[2] ? 'B' : '-', b4[3] ? 'A' : '-'));
        add(C, "Depth write mask", boolStr(getb(GL_DEPTH_WRITEMASK)));
    }

    void captureRasterState() {
        GLfloat f4[4];
        GLint   i2[2];
        const char* C;

        C = "Capabilities";
        for (const EnumName& e : kCaps)
            add(C, e.name, glIsEnabled((GLenum)e.value) ? "enabled" : "disabled");

        C = "Depth";
        add(C, "Depth func", enumStr(kCompare, geti(GL_DEPTH_FUNC)));

        C = "Blending";
        add(C, "Src RGB / Alpha", enumStr(kBlendFactors, geti(GL_BLEND_SRC_RGB)) + " / " +
                                  enumStr(kBlendFactors, geti(GL_BLEND_SRC_ALPHA)));
        add(C, "Dst RGB / Alpha", enumStr(kBlendFactors, geti(GL_BLEND_DST_RGB)) + " / " +
                                  enumStr(kBlendFactors, geti(GL_BLEND_DST_ALPHA)));
        add(C, "Equation RGB / Alpha", enumStr(kBlendEq, geti(GL_BLEND_EQUATION_RGB)) + " / " +
                                       enumStr(kBlendEq, geti(GL_BLEND_EQUATION_ALPHA)));
        glGetFloatv(GL_BLEND_COLOR, f4);
        add(C, "Blend color", vec4Str(f4));

        C = "Rasterization";
        add(C, "Cull face mode", enumStr(kFaces, geti(GL_CULL_FACE_MODE)));
        add(C, "Front face", enumStr(kFaces, geti(GL_FRONT_FACE)));
        glGetIntegerv(GL_POLYGON_MODE, i2);
        add(C, "Polygon mode", enumStr(kPolyMode, i2[0]));
        add(C, "Polygon offset (factor, units)",
            fmt("%.3f, %.3f", getf(GL_POLYGON_OFFSET_FACTOR), getf(GL_POLYGON_OFFSET_UNITS)));
        add(C, "Line width", fmt("%.2f", getf(GL_LINE_WIDTH)));
        add(C, "Point size", fmt("%.2f", getf(GL_POINT_SIZE)));
        add(C, "Primitive restart index", fmt("%d", geti(GL_PRIMITIVE_RESTART_INDEX)));

        C = "Stencil";
        auto face = [&](const char* name, GLenum func, GLenum ref, GLenum vmask,
                        GLenum sfail, GLenum dpfail, GLenum dppass, GLenum wmask) {
            std::string n = name;
            add(C, n + " func / ref / mask",
                fmt("%s / %d / 0x%X", enumStr(kCompare, geti(func)).c_str(), geti(ref), geti(vmask)));
            add(C, n + " sfail / dpfail / dppass",
                enumStr(kStencilOp, geti(sfail)) + " / " + enumStr(kStencilOp, geti(dpfail)) + " / " +
                enumStr(kStencilOp, geti(dppass)));
            add(C, n + " write mask", fmt("0x%X", geti(wmask)));
        };
        face("Front", GL_STENCIL_FUNC, GL_STENCIL_REF, GL_STENCIL_VALUE_MASK,
             GL_STENCIL_FAIL, GL_STENCIL_PASS_DEPTH_FAIL, GL_STENCIL_PASS_DEPTH_PASS, GL_STENCIL_WRITEMASK);
        face("Back", GL_STENCIL_BACK_FUNC, GL_STENCIL_BACK_REF, GL_STENCIL_BACK_VALUE_MASK,
             GL_STENCIL_BACK_FAIL, GL_STENCIL_BACK_PASS_DEPTH_FAIL, GL_STENCIL_BACK_PASS_DEPTH_PASS,
             GL_STENCIL_BACK_WRITEMASK);

        C = "Pixel store";
        add(C, "Unpack alignment / row length", fmt("%d / %d", geti(GL_UNPACK_ALIGNMENT), geti(GL_UNPACK_ROW_LENGTH)));
        add(C, "Pack alignment / row length",   fmt("%d / %d", geti(GL_PACK_ALIGNMENT), geti(GL_PACK_ROW_LENGTH)));
    }

    void captureBindings() {
        const char* C = "Bindings";

        GLint prog = geti(GL_CURRENT_PROGRAM);
        GLint vao  = geti(GL_VERTEX_ARRAY_BINDING);
        add(C, "Current program",     prog ? fmt("program #%d", prog) : "0 (none)");
        add(C, "Vertex array object", vao ? fmt("VAO #%d", vao) : "0 (none)");

        struct Target { GLenum pname; const char* name; };
        static const Target targets[] = {
            { GL_ARRAY_BUFFER_BINDING,              "GL_ARRAY_BUFFER" },
            { GL_ELEMENT_ARRAY_BUFFER_BINDING,      "GL_ELEMENT_ARRAY_BUFFER (VAO)" },
            { GL_UNIFORM_BUFFER_BINDING,            "GL_UNIFORM_BUFFER" },
            { GL_COPY_READ_BUFFER_BINDING,          "GL_COPY_READ_BUFFER" },
            { GL_COPY_WRITE_BUFFER_BINDING,         "GL_COPY_WRITE_BUFFER" },
            { GL_PIXEL_PACK_BUFFER_BINDING,         "GL_PIXEL_PACK_BUFFER" },
            { GL_PIXEL_UNPACK_BUFFER_BINDING,       "GL_PIXEL_UNPACK_BUFFER" },
            { GL_TRANSFORM_FEEDBACK_BUFFER_BINDING, "GL_TRANSFORM_FEEDBACK_BUFFER" },
#ifdef GL_DRAW_INDIRECT_BUFFER_BINDING
            { GL_DRAW_INDIRECT_BUFFER_BINDING,      "GL_DRAW_INDIRECT_BUFFER" },
#endif
#ifdef GL_SHADER_STORAGE_BUFFER_BINDING
            { GL_SHADER_STORAGE_BUFFER_BINDING,     "GL_SHADER_STORAGE_BUFFER" },
#endif
        };
        for (const Target& t : targets) {
            GLint id = geti(t.pname);
            add(C, t.name, bufRef(id));
            noteBuffer(id, t.name);
        }

        // puntos de binding indexados de ubo
        GLint maxUbo = std::min(geti(GL_MAX_UNIFORM_BUFFER_BINDINGS), 16);
        for (GLint i = 0; i < maxUbo; ++i) {
            GLint id = 0;
            glGetIntegeri_v(GL_UNIFORM_BUFFER_BINDING, i, &id);
            if (!id) continue;

            GLint64 off = 0, sz = 0;
            glGetInteger64i_v(GL_UNIFORM_BUFFER_START, i, &off);
            glGetInteger64i_v(GL_UNIFORM_BUFFER_SIZE, i, &sz);
            std::string size = sz ? fmt("%lld", (long long)sz) : "whole buffer";
            add("Indexed UBO bindings", fmt("binding %d", i),
                fmt("buffer #%d  offset %lld  size %s", id, (long long)off, size.c_str()));
            noteBuffer(id, fmt("UBO[%d]", i));
        }

#ifdef GL_SHADER_STORAGE_BUFFER_BINDING
        GLint maxSsbo = std::min(geti(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS), 16);
        for (GLint i = 0; i < maxSsbo; ++i) {
            GLint id = 0;
            glGetIntegeri_v(GL_SHADER_STORAGE_BUFFER_BINDING, i, &id);
            if (!id) continue;
            add("Indexed SSBO bindings", fmt("binding %d", i), fmt("buffer #%d", id));
            noteBuffer(id, fmt("SSBO[%d]", i));
        }
#endif

        // unidades de textura (cambia la acctiva un rato y la restauro al final)
        GLint active = geti(GL_ACTIVE_TEXTURE);
        add("Texture units", "Active unit", fmt("GL_TEXTURE%d", active - (GLint)GL_TEXTURE0));

        GLint units = std::min(geti(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS), 16);
        for (GLint u = 0; u < units; ++u) {
            glActiveTexture(GL_TEXTURE0 + u);

            std::string s;
            auto part = [&](const char* name, GLenum binding) {
                GLint id = geti(binding);
                if (!id) return;
                s += fmt("%s:#%d  ", name, id);
                texUse_[id].push_back(fmt("unit %d", u));
            };
            part("2D", GL_TEXTURE_BINDING_2D);
            part("3D", GL_TEXTURE_BINDING_3D);
            part("Cube", GL_TEXTURE_BINDING_CUBE_MAP);
            part("2DArray", GL_TEXTURE_BINDING_2D_ARRAY);

            if (GLint sm = geti(GL_SAMPLER_BINDING)) s += fmt("sampler:#%d", sm);
            while (!s.empty() && s.back() == ' ') s.pop_back();

            if (!s.empty()) add("Texture units", fmt("Unit %d", u), s);
        }
        glActiveTexture(active);
    }

    void captureVertexAttribs() {
        const char* C = "Vertex attributes (current VAO)";
        GLint n = std::min(geti(GL_MAX_VERTEX_ATTRIBS), 16);

        for (GLint i = 0; i < n; ++i) {
            GLint enabled = 0;
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &enabled);
            if (!enabled) continue;

            GLint size = 0, type = 0, norm = 0, stride = 0, integer = 0, div = 0, buf = 0;
            void* ptr = nullptr;
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_SIZE, &size);
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_TYPE, &type);
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &norm);
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &stride);
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_INTEGER, &integer);
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_DIVISOR, &div);
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &buf);
            glGetVertexAttribPointerv(i, GL_VERTEX_ATTRIB_ARRAY_POINTER, &ptr);

            std::string divStr = div ? fmt("  divisor %d", div) : "";
            add(C, fmt("attrib %d", i),
                fmt("%d x %s%s%s  stride %d  offset %llu  buf #%d%s", size, enumStr(kTypes, type).c_str(),
                    norm ? " (norm)" : "", integer ? " (int)" : "", stride,
                    (unsigned long long)(std::uintptr_t)ptr, buf, divStr.c_str()));
            noteBuffer(buf, fmt("VAO attrib %d", i));
        }
    }

    void captureFramebuffer() {
        const char* C = "Framebuffer";
        GLint draw = geti(GL_DRAW_FRAMEBUFFER_BINDING);
        GLint read = geti(GL_READ_FRAMEBUFFER_BINDING);
        add(C, "Draw framebuffer", draw ? fmt("FBO #%d", draw) : "0 (default)");
        add(C, "Read framebuffer", read ? fmt("FBO #%d", read) : "0 (default)");
        if (!draw) return;

        add(C, "Status", enumStr(kFbStatus, glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)));

        auto attachment = [&](GLenum a, const std::string& label) {
            GLint type = 0, name = 0;
            glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, a, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &type);
            if (type == GL_NONE) return;
            glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, a, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &name);

            add(C, label, fmt("%s #%d", type == GL_TEXTURE ? "texture" : "renderbuffer", name));
            if (type == GL_TEXTURE) texUse_[name].push_back(fmt("FBO #%d %s", draw, label.c_str()));
        };
        for (int a = 0; a < 8; ++a) attachment(GL_COLOR_ATTACHMENT0 + a, fmt("Color attachment %d", a));
        attachment(GL_DEPTH_ATTACHMENT, "Depth attachment");
        attachment(GL_STENCIL_ATTACHMENT, "Stencil attachment");
    }

    void captureBuffers() {
        buffers_.clear();
        GLint saved = geti(GL_COPY_READ_BUFFER_BINDING);

        for (GLuint id = 1; id <= (GLuint)cfg.maxBufferId; ++id) {
            if (!glIsBuffer(id)) continue;

            BufferInfo b;
            b.id = id;
            glBindBuffer(GL_COPY_READ_BUFFER, id);
            glGetBufferParameteri64v(GL_COPY_READ_BUFFER, GL_BUFFER_SIZE, &b.size);
            glGetBufferParameteriv(GL_COPY_READ_BUFFER, GL_BUFFER_USAGE, &b.usage);
            glGetBufferParameteriv(GL_COPY_READ_BUFFER, GL_BUFFER_MAPPED, &b.mapped);
            b.boundAs = usageOf(boundBy_, id);
            buffers_.push_back(b);
        }

        readSelectedBuffer();
        glBindBuffer(GL_COPY_READ_BUFFER, saved);
    }

    // lee el contenido del buffer elegido y marca los bytes que cambiaron
    void readSelectedBuffer() {
        const BufferInfo* sel = nullptr;
        for (const BufferInfo& b : buffers_)
            if (b.id == selBuffer_) sel = &b;

        if (!sel) {
            bufData_.clear();
            bufChanged_.clear();
            bufShownId_ = 0;
            bufStatus_ = selBuffer_ ? "buffer no longer exists" : "";
            return;
        }
        if (!bufLive_ && !bufDirty_) return;

        GLint64 off = std::min<GLint64>(std::max(bufOffset_, 0), sel->size) & ~3LL;
        GLint64 n   = std::min<GLint64>({ (GLint64)std::max(bufBytes_, 4),
                                          (GLint64)cfg.maxReadBytes, sel->size - off });

        std::vector<uint8_t> fresh((size_t)std::max<GLint64>(n, 0));
        bufStatus_.clear();

        if (n > 0) {
            glBindBuffer(GL_COPY_READ_BUFFER, sel->id);
            drainErrors(false);
            glGetBufferSubData(GL_COPY_READ_BUFFER, (GLintptr)off, (GLsizeiptr)n, fresh.data());
            if (glGetError() != GL_NO_ERROR) {
                fresh.clear();
                bufStatus_ = "glGetBufferSubData failed (buffer currently mapped?)";
            }
        }

        // si es el mismo rango que antes comparo byte a byte, si no arranca de cero
        bool same = bufShownId_ == sel->id && bufShownOff_ == off && bufData_.size() == fresh.size();
        std::vector<double> ch(fresh.size(), kNever);
        if (same) {
            ch = bufChanged_;
            for (size_t i = 0; i < fresh.size(); ++i)
                if (fresh[i] != bufData_[i]) ch[i] = now_;
        }

        bufData_.swap(fresh);
        bufChanged_.swap(ch);
        bufShownId_  = sel->id;
        bufShownOff_ = off;
        bufDirty_    = false;
    }

    void captureTextures() {
        textures_.clear();

        struct Target { GLenum target, binding; const char* name; };
        static const Target targets[] = {
            { GL_TEXTURE_2D,       GL_TEXTURE_BINDING_2D,       "2D" },
            { GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BINDING_CUBE_MAP, "Cube map" },
            { GL_TEXTURE_3D,       GL_TEXTURE_BINDING_3D,       "3D" },
            { GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BINDING_2D_ARRAY, "2D array" },
        };
        GLint saved[4];
        for (int i = 0; i < 4; ++i) saved[i] = geti(targets[i].binding);

        for (GLuint id = 1; id <= (GLuint)cfg.maxTextureId; ++id) {
            if (!glIsTexture(id)) continue;

            TexInfo t;
            t.id = id;
            t.targetName = "other";

            // bindear a un target equivocado tira gl_invalid_operation, asi que pruebo hasta que uno ande
            drainErrors(false);
            for (const Target& tg : targets) {
                glBindTexture(tg.target, id);
                if (glGetError() == GL_NO_ERROR) {
                    t.target = tg.target;
                    t.targetName = tg.name;
                    break;
                }
            }

            if (t.target) {
                GLenum level = t.target == GL_TEXTURE_CUBE_MAP ? GL_TEXTURE_CUBE_MAP_POSITIVE_X : t.target;
                glGetTexLevelParameteriv(level, 0, GL_TEXTURE_WIDTH, &t.w);
                glGetTexLevelParameteriv(level, 0, GL_TEXTURE_HEIGHT, &t.h);
                if (t.target == GL_TEXTURE_3D || t.target == GL_TEXTURE_2D_ARRAY)
                    glGetTexLevelParameteriv(level, 0, GL_TEXTURE_DEPTH, &t.d);
                glGetTexLevelParameteriv(level, 0, GL_TEXTURE_INTERNAL_FORMAT, &t.internalFormat);

                glGetTexParameteriv(t.target, GL_TEXTURE_MIN_FILTER, &t.minFilter);
                glGetTexParameteriv(t.target, GL_TEXTURE_MAG_FILTER, &t.magFilter);
                glGetTexParameteriv(t.target, GL_TEXTURE_WRAP_S, &t.wrapS);
                glGetTexParameteriv(t.target, GL_TEXTURE_WRAP_T, &t.wrapT);
            }

            t.usedBy = usageOf(texUse_, id);
            textures_.push_back(t);
        }

        for (int i = 0; i < 4; ++i) glBindTexture(targets[i].target, saved[i]);
    }

    void capturePrograms() {
        programs_.clear();
        uniforms_.clear();
        blocks_.clear();

        GLint cur = geti(GL_CURRENT_PROGRAM);
        if (!selProgram_ && cur) selProgram_ = (GLuint)cur;

        for (GLuint id = 1; id <= (GLuint)cfg.maxProgramId; ++id) {
            if (!glIsProgram(id)) continue;

            ProgInfo p;
            p.id = id;
            p.inUse = (GLint)id == cur;
            glGetProgramiv(id, GL_LINK_STATUS, &p.linked);
            glGetProgramiv(id, GL_VALIDATE_STATUS, &p.validated);
            glGetProgramiv(id, GL_ACTIVE_UNIFORMS, &p.nUniforms);
            glGetProgramiv(id, GL_ACTIVE_ATTRIBUTES, &p.nAttribs);
            glGetProgramiv(id, GL_ATTACHED_SHADERS, &p.nShaders);
            programs_.push_back(p);

            if (id == selProgram_ && p.linked) {
                readBlocks(p);
                readUniforms(p);
            }
        }
    }

    void readBlocks(const ProgInfo& p) {
        GLint count = 0, maxLen = 0;
        glGetProgramiv(p.id, GL_ACTIVE_UNIFORM_BLOCKS, &count);
        glGetProgramiv(p.id, GL_ACTIVE_UNIFORM_BLOCK_MAX_NAME_LENGTH, &maxLen);
        std::vector<char> name((size_t)std::max(maxLen, 1) + 1);

        for (GLint b = 0; b < count; ++b) {
            BlockInfo info;
            GLsizei len = 0;
            glGetActiveUniformBlockName(p.id, (GLuint)b, (GLsizei)name.size(), &len, name.data());
            glGetActiveUniformBlockiv(p.id, (GLuint)b, GL_UNIFORM_BLOCK_BINDING, &info.binding);
            glGetActiveUniformBlockiv(p.id, (GLuint)b, GL_UNIFORM_BLOCK_DATA_SIZE, &info.dataSize);
            glGetIntegeri_v(GL_UNIFORM_BUFFER_BINDING, (GLuint)info.binding, &info.buffer);
            info.name = name.data();
            blocks_.push_back(info);
        }
    }

    // valor actual de un uniform como texto. las matrices salen por columnas, como las guarda gl
    static std::string readUniformValue(GLuint prog, GLint loc, GLenum type) {
        const TypeInfo* ti = findTypeInfo(type);
        if (!ti) return "(unsupported type)";

        GLfloat fv[16] = {};
        GLint   iv[16] = {};
        GLuint  uv[16] = {};
        if (ti->kind == 'f')      glGetUniformfv(prog, loc, fv);
        else if (ti->kind == 'i') glGetUniformiv(prog, loc, iv);
        else                      glGetUniformuiv(prog, loc, uv);

        std::string out;
        for (int c = 0; c < ti->comps; ++c) {
            if (c) out += (ti->row < ti->comps && c % ti->row == 0) ? "\n" : ", ";
            if (ti->kind == 'f')      out += fmt("%.4g", fv[c]);
            else if (ti->kind == 'i') out += fmt("%d", iv[c]);
            else                      out += fmt("%u", uv[c]);
        }
        return out;
    }

    void readUniforms(const ProgInfo& p) {
        GLint maxLen = 0;
        glGetProgramiv(p.id, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLen);
        std::vector<char> name((size_t)std::max(maxLen, 1) + 1);

        for (GLint i = 0; i < p.nUniforms; ++i) {
            GLsizei len = 0;
            GLint   size = 0;
            GLenum  type = 0;
            glGetActiveUniform(p.id, (GLuint)i, (GLsizei)name.size(), &len, &size, &type, name.data());

            UniformInfo u;
            u.name = name.data();
            u.size = size;
            u.type = enumStr(kTypes, type);
            u.loc  = glGetUniformLocation(p.id, name.data());

            if (u.loc >= 0) {
                u.value = readUniformValue(p.id, u.loc, type);
            } else {
                // location -1: es miembro de un uniform block, digo de cual
                GLuint idx = (GLuint)i;
                GLint  block = -1;
                glGetActiveUniformsiv(p.id, 1, &idx, GL_UNIFORM_BLOCK_INDEX, &block);
                u.value = (block >= 0 && block < (GLint)blocks_.size())
                              ? "(in block " + blocks_[(size_t)block].name + ")"
                              : "(uniform block member)";
            }

            u.changedAt = track(fmt("uniform/%u/", p.id) + u.name, u.value);
            uniforms_.push_back(u);
        }
    }

    // ---------------------------------------------------------------- ui ---
    template <class F>
    void tab(const char* label, int index, F body) {
        ImGuiTabItemFlags flags = forceTab_ == index ? ImGuiTabItemFlags_SetSelected : 0;
        if (ImGui::BeginTabItem(label, nullptr, flags)) {
            body();
            ImGui::EndTabItem();
        }
    }

    // va del color de texto al amarillo y vuelve, segun hace cuanto cambio
    ImVec4 flash(double changedAt) const {
        ImVec4 base = ImGui::GetStyleColorVec4(ImGuiCol_Text);
        float  t = (float)((ImGui::GetTime() - changedAt) / std::max(0.05f, cfg.flashSeconds));
        if (t < 0.f || t >= 1.f) return base;

        ImVec4 hot(1.f, 0.78f, 0.15f, 1.f);
        return ImVec4(hot.x + (base.x - hot.x) * t,
                      hot.y + (base.y - hot.y) * t,
                      hot.z + (base.z - hot.z) * t, 1.f);
    }

    bool recentlyChanged(double changedAt) const {
        return ImGui::GetTime() - changedAt < cfg.flashSeconds;
    }

    void drawHeader() {
        ImGui::TextDisabled("%s", glRenderer_.c_str());
        ImGui::TextDisabled("%s", glVersion_.c_str());

        ImGui::Checkbox("Pause", &paused_);
        ImGui::SameLine(); ImGui::SetNextItemWidth(90);
        ImGui::SliderInt("every N frames", &updateEvery_, 1, 60);
        ImGui::SameLine(); ImGui::SetNextItemWidth(90);
        ImGui::SliderFloat("flash s", &cfg.flashSeconds, 0.1f, 5.f, "%.1f");

        if (ImGui::Button("Copy snapshot")) ImGui::SetClipboardText(snapshotText().c_str());
        ImGui::SameLine();
        float w = std::max(50.f, ImGui::GetContentRegionAvail().x - 190.f);
        ImGui::PlotLines("##hist", hist_, kHist, (int)(histPos_ % kHist), "state changes / capture",
                         0.f, FLT_MAX, ImVec2(w, 36));
        ImGui::Separator();
    }

    void uiState() {
        filter_.Draw("Filter", 200);
        ImGui::SameLine();
        ImGui::Checkbox("only changed", &onlyChanged_);

        // las entradas de una misma categoria vienen seguidas
        for (size_t i = 0; i < entries_.size();) {
            size_t j = i;
            while (j < entries_.size() && entries_[j].cat == entries_[i].cat) ++j;

            std::vector<const Entry*> rows;
            for (size_t k = i; k < j; ++k) {
                const Entry& e = entries_[k];
                if (!filter_.PassFilter(e.name.c_str()) && !filter_.PassFilter(e.val.c_str())) continue;
                if (onlyChanged_ && !recentlyChanged(e.changedAt)) continue;
                rows.push_back(&e);
            }

            if (!rows.empty()) {
                ImGui::PushID((int)i);
                if (ImGui::CollapsingHeader(entries_[i].cat.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                    constexpr ImGuiTableFlags flags =
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;
                    if (ImGui::BeginTable("t", 2, flags)) {
                        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.45f);
                        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.55f);
                        for (const Entry* e : rows) {
                            ImGui::TableNextRow();
                            ImGui::TableNextColumn(); ImGui::TextUnformatted(e->name.c_str());
                            ImGui::TableNextColumn(); ImGui::TextColored(flash(e->changedAt), "%s", e->val.c_str());
                        }
                        ImGui::EndTable();
                    }
                }
                ImGui::PopID();
            }
            i = j;
        }
    }

    void uiBuffers() {
        ImGui::TextDisabled("Names probed: 1..%d. A name only exists once it has been bound (glIsBuffer).",
                            cfg.maxBufferId);

        constexpr ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                          ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable;
        if (ImGui::BeginTable("bufs", 5, flags, ImVec2(0, 170))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("ID");
            ImGui::TableSetupColumn("Size");
            ImGui::TableSetupColumn("Usage");
            ImGui::TableSetupColumn("Mapped");
            ImGui::TableSetupColumn("Currently bound as");
            ImGui::TableHeadersRow();

            for (const BufferInfo& b : buffers_) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                if (ImGui::Selectable(fmt("#%u", b.id).c_str(), selBuffer_ == b.id, ImGuiSelectableFlags_SpanAllColumns)) {
                    selBuffer_ = b.id;
                    bufDirty_ = true;
                }
                ImGui::TableNextColumn(); ImGui::Text("%lld B", (long long)b.size);
                ImGui::TableNextColumn(); ImGui::TextUnformatted(stripGl(enumStr(kUsage, b.usage)).c_str());
                ImGui::TableNextColumn(); ImGui::TextUnformatted(b.mapped ? "yes" : "no");
                ImGui::TableNextColumn(); ImGui::TextUnformatted(b.boundAs.empty() ? "-" : b.boundAs.c_str());
            }
            ImGui::EndTable();
        }

        ImGui::Separator();
        if (!selBuffer_) {
            ImGui::TextDisabled("Select a buffer to view its contents live.");
            return;
        }

        uiBufferControls();
        if (bufData_.empty()) return;

        if (bufFormat_ == kF32) uiFloatStats();
        uiBufferDump();
    }

    void uiBufferControls() {
        static const char* names[] = { kBufFmts[0].name, kBufFmts[1].name, kBufFmts[2].name,
                                       kBufFmts[3].name, kBufFmts[4].name, kBufFmts[5].name };
        bool changed = false;

        ImGui::Text("Buffer #%u", selBuffer_);
        ImGui::SameLine();
        ImGui::Checkbox("Live", &bufLive_);

        ImGui::SetNextItemWidth(120);
        changed |= ImGui::Combo("Format", &bufFormat_, names, IM_ARRAYSIZE(names));
        ImGui::SameLine(); ImGui::SetNextItemWidth(110);
        changed |= ImGui::InputInt("Offset", &bufOffset_, 16, 256);
        ImGui::SameLine(); ImGui::SetNextItemWidth(110);
        changed |= ImGui::InputInt("Bytes", &bufBytes_, 64, 1024);

        bufOffset_ = std::max(0, bufOffset_ & ~3);
        bufBytes_  = std::clamp(bufBytes_, 4, cfg.maxReadBytes);
        if (changed) bufDirty_ = true;

        if (!bufLive_ && ImGui::Button("Refresh")) bufDirty_ = true;
        if (!bufStatus_.empty()) ImGui::TextColored(ImVec4(1, .4f, .4f, 1), "%s", bufStatus_.c_str());
    }

    // min / max / media + grafico para el modo float32
    void uiFloatStats() {
        std::vector<float> fl(bufData_.size() / 4);
        std::memcpy(fl.data(), bufData_.data(), fl.size() * 4);

        float  mn = INFINITY, mx = -INFINITY;
        double sum = 0;
        int    bad = 0, cnt = 0;
        for (float f : fl) {
            if (!std::isfinite(f)) { ++bad; continue; }
            mn = std::min(mn, f);
            mx = std::max(mx, f);
            sum += f;
            ++cnt;
        }
        if (cnt) ImGui::Text("min %.4g   max %.4g   mean %.4g   non-finite %d", mn, mx, sum / cnt, bad);
        ImGui::PlotLines("##fplot", fl.data(), (int)std::min<size_t>(fl.size(), 4096), 0, nullptr,
                         FLT_MAX, FLT_MAX, ImVec2(-1, 50));
    }

    // agrega un elemento del buffer a la linea segun el formato elegido
    void appendCell(std::string& line, const uint8_t* p, size_t colInRow) const {
        switch (bufFormat_) {
            case kHex:
                line += fmt("%02X ", p[0]);
                if ((colInRow & 7) == 7) line += " ";       // espacio cada 8 bytes
                break;
            case kU8:  line += fmt("%3u ", p[0]); break;
            case kF32: { float    v; std::memcpy(&v, p, 4); line += fmt("%12.5g ", v); break; }
            case kI32: { int32_t  v; std::memcpy(&v, p, 4); line += fmt("%12d ", v);   break; }
            case kU32: { uint32_t v; std::memcpy(&v, p, 4); line += fmt("%12u ", v);   break; }
            case kU16: { uint16_t v; std::memcpy(&v, p, 2); line += fmt("%6u ", v);    break; }
        }
    }

    void uiBufferDump() {
        const size_t n = bufData_.size();
        const BufFmtInfo& f = kBufFmts[bufFormat_];
        const size_t rowBytes = (size_t)(f.elemSize * f.perRow);
        const int rows = (int)((n + rowBytes - 1) / rowBytes);

        // color de la fila = el del byte que cambio mas reciente
        auto rowColor = [&](size_t from, size_t to) {
            double latest = kNever;
            for (size_t i = from; i < to && i < n; ++i) latest = std::max(latest, bufChanged_[i]);
            return flash(latest);
        };

        if (ImGui::BeginChild("bufview", ImVec2(0, 0), GLI_CHILD_BORDER)) {
            ImGuiListClipper clip;
            clip.Begin(rows);
            while (clip.Step()) {
                for (int r = clip.DisplayStart; r < clip.DisplayEnd; ++r) {
                    size_t from = (size_t)r * rowBytes;
                    size_t to   = std::min(n, from + rowBytes);

                    std::string line = fmt("%08llX  ", (unsigned long long)(bufShownOff_ + (GLint64)from));
                    for (size_t o = from; o + (size_t)f.elemSize <= to; o += (size_t)f.elemSize)
                        appendCell(line, &bufData_[o], o - from);

                    if (bufFormat_ == kHex) {
                        line += " |";
                        for (size_t o = from; o < to; ++o)
                            line += (bufData_[o] >= 32 && bufData_[o] < 127) ? (char)bufData_[o] : '.';
                        line += "|";
                    }
                    ImGui::TextColored(rowColor(from, to), "%s", line.c_str());
                }
            }
        }
        ImGui::EndChild();
    }

    void uiTextures() {
        ImGui::TextDisabled("Names probed: 1..%d. 2D textures are previewed live (V-flipped to GL convention).",
                            cfg.maxTextureId);

        constexpr ImGuiTableFlags flags =
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;
        if (!ImGui::BeginTable("tex", 6, flags)) return;

        ImGui::TableSetupColumn("Preview", ImGuiTableColumnFlags_WidthFixed, 80);
        ImGui::TableSetupColumn("ID");
        ImGui::TableSetupColumn("Target / size");
        ImGui::TableSetupColumn("Format");
        ImGui::TableSetupColumn("Sampling");
        ImGui::TableSetupColumn("Used by");
        ImGui::TableHeadersRow();

        for (const TexInfo& t : textures_) {
            ImGui::TableNextRow(ImGuiTableRowFlags_None, 72);

            ImGui::TableNextColumn();
            if (t.target == GL_TEXTURE_2D && t.w > 0 && t.h > 0) {
                float k = std::min(72.f / t.w, 72.f / t.h);
                ImGui::Image((ImTextureID)(intptr_t)t.id, ImVec2(t.w * k, t.h * k), ImVec2(0, 1), ImVec2(1, 0));
            } else {
                ImGui::TextDisabled("n/a");
            }

            ImGui::TableNextColumn();
            ImGui::Text("#%u", t.id);

            ImGui::TableNextColumn();
            std::string depth = t.d ? fmt(" x %d", t.d) : "";
            ImGui::Text("%s\n%d x %d%s", t.targetName.c_str(), t.w, t.h, depth.c_str());

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(stripGl(enumStr(kFormats, t.internalFormat)).c_str());

            ImGui::TableNextColumn();
            if (t.target) {
                ImGui::Text("min %s\nmag %s\nwrap %s / %s",
                            stripGl(enumStr(kFilters, t.minFilter)).c_str(),
                            stripGl(enumStr(kFilters, t.magFilter)).c_str(),
                            stripGl(enumStr(kWrap, t.wrapS)).c_str(),
                            stripGl(enumStr(kWrap, t.wrapT)).c_str());
            } else {
                ImGui::TextDisabled("-");
            }

            ImGui::TableNextColumn();
            ImGui::TextWrapped("%s", t.usedBy.empty() ? "-" : t.usedBy.c_str());
        }
        ImGui::EndTable();
    }

    void uiPrograms() {
        constexpr ImGuiTableFlags flags =
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;

        if (ImGui::BeginTable("progs", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("ID");
            ImGui::TableSetupColumn("Linked");
            ImGui::TableSetupColumn("Shaders");
            ImGui::TableSetupColumn("Uniforms");
            ImGui::TableSetupColumn("Attribs");
            ImGui::TableHeadersRow();

            for (const ProgInfo& p : programs_) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                std::string label = fmt("#%u%s", p.id, p.inUse ? "  (in use)" : "");
                if (ImGui::Selectable(label.c_str(), selProgram_ == p.id, ImGuiSelectableFlags_SpanAllColumns))
                    selProgram_ = p.id;
                ImGui::TableNextColumn(); ImGui::TextUnformatted(p.linked ? "yes" : "NO");
                ImGui::TableNextColumn(); ImGui::Text("%d", p.nShaders);
                ImGui::TableNextColumn(); ImGui::Text("%d", p.nUniforms);
                ImGui::TableNextColumn(); ImGui::Text("%d", p.nAttribs);
            }
            ImGui::EndTable();
        }

        if (!blocks_.empty()) {
            ImGui::Separator();
            ImGui::Text("Uniform blocks of program #%u", selProgram_);
            if (ImGui::BeginTable("blocks", 4, flags)) {
                ImGui::TableSetupColumn("Name");
                ImGui::TableSetupColumn("Binding");
                ImGui::TableSetupColumn("Size");
                ImGui::TableSetupColumn("Buffer there");
                ImGui::TableHeadersRow();
                for (const BlockInfo& b : blocks_) {
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(b.name.c_str());
                    ImGui::TableNextColumn(); ImGui::Text("%d", b.binding);
                    ImGui::TableNextColumn(); ImGui::Text("%d B", b.dataSize);
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(b.buffer ? fmt("#%d", b.buffer).c_str() : "-");
                }
                ImGui::EndTable();
            }
        }

        ImGui::Separator();
        ImGui::Text("Active uniforms of program #%u (live values)", selProgram_);
        if (ImGui::BeginTable("unis", 4, flags)) {
            ImGui::TableSetupColumn("Name");
            ImGui::TableSetupColumn("Type");
            ImGui::TableSetupColumn("Loc");
            ImGui::TableSetupColumn("Value");
            ImGui::TableHeadersRow();
            for (const UniformInfo& u : uniforms_) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::TextUnformatted(u.name.c_str());
                ImGui::TableNextColumn(); ImGui::TextUnformatted(stripGl(u.type).c_str());
                ImGui::TableNextColumn(); ImGui::Text("%d", u.loc);
                ImGui::TableNextColumn(); ImGui::TextColored(flash(u.changedAt), "%s", u.value.c_str());
            }
            ImGui::EndTable();
        }
    }

    void uiErrors() {
        if (ImGui::Button("Clear")) errors_.clear();
        ImGui::SameLine();
        ImGui::TextDisabled("Errors your app raised between captures (glGetError is drained for you).");

        if (errors_.empty()) {
            ImGui::TextColored(ImVec4(.4f, 1, .4f, 1), "No GL errors.");
            return;
        }
        for (auto it = errors_.rbegin(); it != errors_.rend(); ++it) {
            std::string times = it->count > 1 ? fmt("  x%d", it->count) : "";
            ImGui::TextColored(ImVec4(1, .45f, .4f, 1), "frame %llu  %s%s",
                               it->firstFrame, it->msg.c_str(), times.c_str());
        }
    }
};

}  // namespace glinspector

#undef GLI_CHILD_BORDER