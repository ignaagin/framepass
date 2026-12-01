
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include "glinspector.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static const char* kVS = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec3 aCol;
layout(location=2) in vec2 aUV;
layout(std140) uniform Params { vec4 tint; vec4 misc; };
uniform mat4 uRot;
out vec3 vCol; out vec2 vUV;
void main() { vCol = aCol * tint.rgb; vUV = aUV; gl_Position = uRot * vec4(aPos, 0.0, 1.0); })";

static const char* kFS = R"(#version 330 core
in vec3 vCol; in vec2 vUV; out vec4 frag;
uniform sampler2D uTex;
layout(std140) uniform Params { vec4 tint; vec4 misc; };
void main() { frag = vec4(vCol * texture(uTex, vUV).rgb, tint.a); })";

static GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, nullptr, log); std::fprintf(stderr, "shader: %s\n", log); std::exit(1); }
    return s;
}

static void setCap(GLenum cap, bool on) { if (on) glEnable(cap); else glDisable(cap); }

int main(int argc, char** argv) {
    int maxFrames = -1, viewBuffer = 0; const char* shotPath = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--frames") && i + 1 < argc) maxFrames = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--view-buffer") && i + 1 < argc) viewBuffer = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--shot") && i + 1 < argc) shotPath = argv[++i];
    }

    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    GLFWwindow* win = glfwCreateWindow(1280, 760, "OpenGL Inspector demo", nullptr, nullptr);
    if (!win) { std::fprintf(stderr, "window creation failed\n"); return 1; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::fprintf(stderr, "glewInit failed\n"); return 1; }
    glGetError();   // GLEW can leave a stale GL_INVALID_ENUM on core profiles sumtimes

    IMGUI_CHECKVERSION(); ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(win, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    GLuint prog = glCreateProgram();
    GLuint vs = compile(GL_VERTEX_SHADER, kVS), fs = compile(GL_FRAGMENT_SHADER, kFS);
    glAttachShader(prog, vs); glAttachShader(prog, fs); glLinkProgram(prog);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint uRot = glGetUniformLocation(prog, "uRot");
    glUseProgram(prog); glUniform1i(glGetUniformLocation(prog, "uTex"), 0);
    glUniformBlockBinding(prog, glGetUniformBlockIndex(prog, "Params"), 0);

    float verts[4][7] = {   // pos.xy, color.rgb, uv
        { -0.5f, -0.5f, 1, 0.3f, 0.3f, 0, 0 }, {  0.5f, -0.5f, 0.3f, 1, 0.3f, 1, 0 },
        {  0.5f,  0.5f, 0.3f, 0.3f, 1, 1, 1 }, { -0.5f,  0.5f, 1, 1, 0.3f, 0, 1 } };
    unsigned short idx[6] = { 0, 1, 2, 2, 3, 0 };
    GLuint vao, vbo, ebo, ubo;
    glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof verts, verts, GL_DYNAMIC_DRAW);
    glGenBuffers(1, &ebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof idx, idx, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 28, (void*)0);  glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 28, (void*)8);  glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 28, (void*)20); glEnableVertexAttribArray(2);
    glGenBuffers(1, &ubo); glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, 32, nullptr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);

    std::vector<unsigned char> checker(64 * 64 * 4);
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        unsigned char c = ((x / 8 + y / 8) & 1) ? 255 : 90; unsigned char* p = &checker[(y * 64 + x) * 4];
        p[0] = p[1] = p[2] = c; p[3] = 255;
    }
    GLuint tex; glGenTextures(1, &tex); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, checker.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

    GLuint fboTex, fbo;   // offscreen pass: its colour texture shows up live in the tex tab
    glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, tex);

    bool blend = true, depth = false, cull = false, wire = false, scissor = false, inspectorOpen = true;
    float clear[3] = { 0.08f, 0.09f, 0.12f };
    bool triggerError = false;
    glinspector::Inspector inspector;
    if (viewBuffer) inspector.selectBuffer((GLuint)viewBuffer);

    for (int frame = 0; !glfwWindowShouldClose(win); ++frame) {
        glfwPollEvents();
        float t = (float)glfwGetTime();

        for (int i = 0; i < 4; ++i) {
            float sx = (i == 0 || i == 3) ? -1.f : 1.f, sy = (i < 2) ? -1.f : 1.f;
            verts[i][0] = 0.5f * sx * (1.f + 0.25f * std::sin(t * 2.f + i));
            verts[i][1] = 0.5f * sy * (1.f + 0.25f * std::cos(t * 1.7f + i));
        }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof verts, verts);
        float params[8] = { 1, 1, 1, 0.65f + 0.35f * std::sin(t), t, (float)frame, 0, 0 };
        glBindBuffer(GL_UNIFORM_BUFFER, ubo); glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof params, params);
        float c = std::cos(t * 0.5f), s = std::sin(t * 0.5f);
        float rot[16] = { c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };

        auto drawQuad = [&] {
            glUseProgram(prog); glUniformMatrix4fv(uRot, 1, GL_FALSE, rot);
            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
        };

        // offscreen pass
        glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 256, 256);
        glDisable(GL_SCISSOR_TEST); glClearColor(0.5f + 0.5f * std::sin(t), 0.2f, 0.4f, 1); glClear(GL_COLOR_BUFFER_BIT);
        drawQuad();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // main pass
        int fw, fh; glfwGetFramebufferSize(win, &fw, &fh);
        glViewport(0, 0, fw, fh);
        setCap(GL_BLEND, blend); setCap(GL_DEPTH_TEST, depth); setCap(GL_CULL_FACE, cull); setCap(GL_SCISSOR_TEST, scissor);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glScissor(fw / 8, fh / 8, fw * 3 / 4, fh * 3 / 4);
        glPolygonMode(GL_FRONT_AND_BACK, wire ? GL_LINE : GL_FILL);
        glClearColor(clear[0], clear[1], clear[2], 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawQuad();
        if (triggerError) { glBindTexture(0xFFFF, 0); triggerError = false; }   

        inspector.capture();

        ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::Begin("Demo controls (these change real GL state)");
        ImGui::Checkbox("GL_BLEND", &blend); ImGui::Checkbox("GL_DEPTH_TEST", &depth);
        ImGui::Checkbox("GL_CULL_FACE", &cull); ImGui::Checkbox("GL_SCISSOR_TEST", &scissor);
        ImGui::Checkbox("Wireframe (glPolygonMode)", &wire);
        ImGui::ColorEdit3("Clear color", clear);
        if (ImGui::Button("Raise a GL error")) triggerError = true;
        ImGui::End();
        ImGui::SetNextWindowPos(ImVec2(620, 10), ImGuiCond_FirstUseEver);
        inspector.drawUI(&inspectorOpen);
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if (maxFrames > 0 && frame + 1 == maxFrames) {
            std::printf("%s", inspector.snapshotText().c_str());
            if (shotPath) {
                std::vector<unsigned char> px((size_t)fw * fh * 3);
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadPixels(0, 0, fw, fh, GL_RGB, GL_UNSIGNED_BYTE, px.data());
                if (FILE* f = std::fopen(shotPath, "wb")) {
                    std::fprintf(f, "P6\n%d %d\n255\n", fw, fh);
                    for (int y = fh - 1; y >= 0; --y) std::fwrite(&px[(size_t)y * fw * 3], 1, (size_t)fw * 3, f);
                    std::fclose(f);
                }
            }
            break;
        }
        glfwSwapBuffers(win);
    }

    ImGui_ImplOpenGL3_Shutdown(); ImGui_ImplGlfw_Shutdown(); ImGui::DestroyContext();
    glfwDestroyWindow(win); glfwTerminate();
    return 0;
}
