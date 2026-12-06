#include "LabApplication.h"
#include "LabEntrypoints.h"

#include <array>
#include <algorithm>
#include <cstdio>
#include <vector>

namespace {
using namespace cocos2d;
using Key = EventKeyboard::KeyCode;

constexpr char vertexSource[] = R"(
#ifdef GL_ES
precision mediump float;
#endif
attribute vec4 a_position;
attribute vec4 a_color;
attribute vec2 a_texCoord;
uniform float u_group;
varying float v_group;
varying float v_alpha;
varying vec2 v_uv;
varying vec3 v_worldPos;
void main() {
    v_group = u_group < 0.0 ? a_color.r : u_group;
    v_alpha = a_color.a;
    v_uv = a_texCoord;
    v_worldPos = a_position.xyz;
    gl_Position = CC_PMatrix * a_position;
}
)";

constexpr char fragmentSource[] = R"(
#ifdef GL_ES
precision mediump float;
#endif
uniform vec3 u_warmPos;
uniform vec3 u_coolPos;
uniform int u_useFacing;
varying float v_group;
varying float v_alpha;
varying vec2 v_uv;
varying vec3 v_worldPos;
void main() {
    float group = u_useFacing != 0 ? (gl_FrontFacing ? 0.0 : 1.0) : v_group;
    vec3 position = mix(u_warmPos, u_coolPos, group);
    vec3 color = mix(vec3(1.0, 0.36, 0.09), vec3(0.08, 0.55, 1.0), group);
    vec3 L = normalize((position - v_worldPos) / 128.0);
    vec4 texel = texture2D(CC_Texture0, v_uv);
    gl_FragColor = vec4(texel.rgb * color * max(L.z, 0.0), texel.a * v_alpha);
}
)";

enum class Mode { Original, Sorted, VertexGroup, Facing };

class TransparentLightLab : public LabApplication {
public:
    explicit TransparentLightLab(bool check) : LabApplication("Transparent Sprite lights", check), _check(check) {}

private:
    bool setupScene() override
    {
        auto* director = Director::getInstance();
        director->setProjection(Director::Projection::_2D);
        director->setDepthTest(false);
        auto* texture = makeWhiteTexture();
        auto* program = GLProgram::createWithByteArrays(vertexSource, fragmentSource);
        if (!texture || !program) return false;

        // Two per-group states and one state that takes the group from each Sprite's vertices.
        for (int i = 0; i < 3; ++i) {
            _states[i] = GLProgramState::create(program);
            if (!_states[i].get()) return false;
            _states[i]->setUniformVec3("u_warmPos", Vec3(270, 240, 150));
            _states[i]->setUniformVec3("u_coolPos", Vec3(450, 160, 150));
            _states[i]->setUniformFloat("u_group", i == 2 ? -1.0f : static_cast<float>(i));
            _states[i]->setUniformInt("u_useFacing", 0);
        }
        for (int i = 0; i < static_cast<int>(_sprites.size()); ++i) {
            auto* sprite = Sprite::createWithTexture(texture);
            if (!sprite) return false;
            const bool cool = i % 2 != 0;
            sprite->setScale(220);
            sprite->setPosition(210 + 60 * i, cool ? 178 : 222);
            sprite->setOpacityModifyRGB(false);
            sprite->setBlendFunc(BlendFunc::ALPHA_NON_PREMULTIPLIED);
            sprite->setOpacity(144);
            // Red is a group ID here; all vertices of a Sprite carry the same value.
            sprite->setColor(cool ? Color3B::RED : Color3B::BLACK);
            _sprites[i] = sprite;
            scene()->addChild(sprite, i);
        }
        show(Mode::Original);
        return true;
    }

    void reverseWinding(Sprite* sprite)
    {
        // The default quad indices are shared by the engine; edit a private copy.
        PolygonInfo polygon(sprite->getPolygonInfo());
        auto& mesh = polygon.triangles;
        for (int i = 0; i < mesh.indexCount; i += 3) {
            std::swap(mesh.indices[i + 1], mesh.indices[i + 2]);
        }
        sprite->setPolygonInfo(polygon);
    }

    void show(Mode mode)
    {
        const bool facing = mode == Mode::Facing;
        const bool shared = mode == Mode::VertexGroup || facing;
        _states[2]->setUniformInt("u_useFacing", facing ? 1 : 0);
        for (int i = 0; i < static_cast<int>(_sprites.size()); ++i) {
            int group = i % 2;
            if (group == 1 && facing != (_mode == Mode::Facing)) reverseWinding(_sprites[i]);
            _sprites[i]->setLocalZOrder(mode == Mode::Sorted ? group * 3 + i / 2 : i);
            _sprites[i]->setGLProgramState(_states[shared ? 2 : group]);
        }
        _mode = mode;
        _lastBatches = -1;
    }

    void onKeyReleased(Key key) override
    {
        switch (key) {
        case Key::KEY_1: show(Mode::Original); break;
        case Key::KEY_2: show(Mode::Sorted); break;
        case Key::KEY_3: show(Mode::VertexGroup); break;
        case Key::KEY_4: show(Mode::Facing); break;
        default: break;
        }
    }

    void afterDraw() override
    {
        const auto batches = Director::getInstance()->getRenderer()->getDrawnBatches();
        const char* names[] = {"Original", "Sorted", "Vertex group", "Facing"};
        const char* name = names[static_cast<int>(_mode)];
        if (batches != _lastBatches) {
            char title[128];
            std::snprintf(title, sizeof(title), "%s | Batches: %td | 1: original  2: sorted  3: vertex group  4: facing",
                          name, static_cast<std::ptrdiff_t>(batches));
            setWindowTitle(title);
            _lastBatches = batches;
        }
        if (!_check) return;
        GLint vp[4];
        glGetIntegerv(GL_VIEWPORT, vp);
        std::vector<GLubyte> pixels(static_cast<size_t>(vp[2]) * vp[3] * 4);
        glReadPixels(vp[0], vp[1], vp[2], vp[3], GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        const auto center = readCenterPixel();
        std::printf("%s: %td batches, center RGB(%u,%u,%u)\n", name, static_cast<std::ptrdiff_t>(batches),
                    unsigned(center[0]), unsigned(center[1]), unsigned(center[2]));
        int expected = _mode == Mode::Original ? 6 : (_mode == Mode::Sorted ? 2 : 1);
        if (batches != expected || (_mode == Mode::Sorted && pixels == _reference) ||
            ((_mode == Mode::VertexGroup || _mode == Mode::Facing) && pixels != _reference)) {
            std::fputs("Unexpected batch count or frame comparison.\n", stderr);
            Director::getInstance()->end();
            return;
        }
        switch (_mode) {
        case Mode::Original: _reference.swap(pixels); show(Mode::Sorted); break;
        case Mode::Sorted: show(Mode::VertexGroup); break;
        case Mode::VertexGroup: show(Mode::Facing); break;
        case Mode::Facing: std::puts("Transparent light comparison passed."); pass(); break;
        }
    }

    bool _check;
    Mode _mode = Mode::Original;
    std::ptrdiff_t _lastBatches = -1;
    std::array<Sprite*, 6> _sprites{};
    std::array<RefPtr<GLProgramState>, 3> _states;
    std::vector<GLubyte> _reference;
};
} // namespace

int runTransparentLight(bool check)
{
    TransparentLightLab lab(check);
    return lab.runLab();
}
