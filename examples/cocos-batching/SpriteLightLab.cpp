#include "LabApplication.h"
#include "LabEntrypoints.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <vector>

namespace {

using namespace cocos2d;
using KeyCode = EventKeyboard::KeyCode;

constexpr char vertexSource[] = R"(
#ifdef GL_ES
precision mediump float;
#endif
attribute vec4 a_position;
attribute vec4 a_color;
attribute vec2 a_texCoord;
varying vec3 v_worldPos;
varying vec4 v_color;
varying vec2 v_uv;
void main() {
    v_worldPos = a_position.xyz;
    v_color = a_color;
    v_uv = a_texCoord;
    gl_Position = CC_PMatrix * a_position;
}
)";

constexpr char fragmentSource[] = R"(
#ifdef GL_ES
precision mediump float;
#endif
uniform vec3 u_lightPos;
varying vec3 v_worldPos;
varying vec4 v_color;
varying vec2 v_uv;
void main() {
    vec3 L = normalize((u_lightPos - v_worldPos) / 128.0);
    float diffuse = max(L.z, 0.0); // dot(vec3(0, 0, 1), L)
    vec4 base = texture2D(CC_Texture0, v_uv) * v_color;
    gl_FragColor = vec4(base.rgb * diffuse, base.a);
}
)";

constexpr int columns[] = {180, 360, 540};
constexpr int litY = 265;
constexpr int controlY = 135;
constexpr float lightHeight = 90.0f;
const Color3B tileColor(240, 160, 80);
enum class StateComparison { Off, Shared, Alternating, Grouped };

class SpriteLightLab : public LabApplication {
public:
    explicit SpriteLightLab(bool check) : LabApplication("Cocos Sprite lighting", check), _check(check) {}

private:
    bool setupScene() override
    {
        Director::getInstance()->setProjection(Director::Projection::_2D);
        auto* texture = makeWhiteTexture();
        auto* program = GLProgram::createWithByteArrays(vertexSource, fragmentSource);
        if (!texture || !program) return false;
        _lightState = GLProgramState::create(program);
        _fixedState = GLProgramState::create(program);
        if (!_lightState || !_fixedState.get()) return false;
        _fixedState->setUniformVec3("u_lightPos", Vec3(columns[2], controlY, lightHeight));

        int drawOrder = 0;
        for (int x : columns) {
            for (int y : {litY, controlY}) {
                auto* sprite = Sprite::createWithTexture(texture);
                if (!sprite) return false;
                sprite->setColor(tileColor);
                sprite->setScale(96);
                sprite->setPosition(x, y);
                if (y == litY) {
                    sprite->setGLProgramState(_lightState);
                } else {
                    _defaultState = sprite->getGLProgramState();
                    _lowerSprites.push_back(sprite);
                }
                scene()->addChild(sprite, drawOrder++);
            }
        }
        moveLight();
        return true;
    }

    void moveLight()
    {
        _lightState->setUniformVec3("u_lightPos", Vec3(_onRight ? columns[2] : columns[0], litY, lightHeight));
    }

    void updateTitle(std::ptrdiff_t batches)
    {
        char title[160];
        if (_comparison == StateComparison::Off) {
            std::snprintf(title, sizeof(title), "Sprite light | Top: %s (Space) | Bottom: %s (F) | B: compare batches",
                          _onRight ? "right" : "left", _fixedLowerLight ? "fixed right" : "default");
        } else {
            const char* order = "Shared state";
            if (_comparison == StateComparison::Alternating) order = "A B A B A B";
            if (_comparison == StateComparison::Grouped) order = "A A A B B B";
            std::snprintf(title, sizeof(title), "Sprite light | %s | Batches: %td | B: next", order, batches);
        }
        setWindowTitle(title);
    }

    void nextComparison()
    {
        GLProgramState* lowerState;
        switch (_comparison) {
        case StateComparison::Off:
            _comparison = StateComparison::Shared;
            lowerState = _lightState;
            break;
        case StateComparison::Shared:
            _comparison = StateComparison::Alternating;
            lowerState = _lightState->clone();
            break;
        case StateComparison::Alternating:
            _comparison = StateComparison::Grouped;
            for (auto* sprite : _lowerSprites) sprite->setLocalZOrder(6);
            return;
        case StateComparison::Grouped:
            _comparison = StateComparison::Off;
            lowerState = _fixedLowerLight ? _fixedState.get() : _defaultState.get();
            for (size_t i = 0; i < _lowerSprites.size(); ++i) {
                _lowerSprites[i]->setLocalZOrder(static_cast<int>(2 * i + 1));
            }
            break;
        }
        for (auto* sprite : _lowerSprites) sprite->setGLProgramState(lowerState);
    }

    void onKeyReleased(KeyCode key) override
    {
        if (key == KeyCode::KEY_B) {
            nextComparison();
        } else if (_comparison != StateComparison::Off) {
            return;
        } else if (key == KeyCode::KEY_SPACE) {
            _onRight = !_onRight;
            moveLight();
        } else if (key == KeyCode::KEY_F) {
            _fixedLowerLight = !_fixedLowerLight;
            for (auto* sprite : _lowerSprites) {
                sprite->setGLProgramState(_fixedLowerLight ? _fixedState.get() : _defaultState.get());
            }
        } else {
            return;
        }
        _lastBatches = -1;
    }

    void afterDraw() override
    {
        const auto batches = Director::getInstance()->getRenderer()->getDrawnBatches();
        if (batches != _lastBatches) {
            updateTitle(batches);
            _lastBatches = batches;
        }
        if (!_check) return;
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);
        if (_comparison != StateComparison::Off) {
            std::vector<GLubyte> pixels(size_t(viewport[2]) * viewport[3] * 4);
            glReadPixels(viewport[0], viewport[1], viewport[2], viewport[3], GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            const bool shared = _comparison == StateComparison::Shared;
            const int expectedBatches = shared ? 1 : (_comparison == StateComparison::Grouped ? 2 : 6);
            if (batches != expectedBatches || (!shared && pixels != _sharedFrame)) {
                std::fprintf(stderr, "State comparison failed: %td batches (expected %d).\n",
                             static_cast<std::ptrdiff_t>(batches), expectedBatches);
                Director::getInstance()->end();
                return;
            }
            if (shared) {
                _sharedFrame.swap(pixels);
            } else if (_comparison == StateComparison::Grouped) {
                std::puts("Sprite light: matching RGBA frames, 1 shared batch, 6 alternating batches, 2 grouped batches.");
            }
            onKeyReleased(KeyCode::KEY_B);
            return;
        }
        const Size size = Director::getInstance()->getWinSize();
        for (int y : {litY, controlY}) {
            for (int x : columns) {
                GLubyte rgba[4] = {};
                glReadPixels(viewport[0] + int(x * viewport[2] / size.width),
                             viewport[1] + int(y * viewport[3] / size.height),
                             1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
                const bool lightOnRight = y == controlY || _onRight;
                const int dx = (lightOnRight ? columns[2] : columns[0]) - x;
                const bool lit = y == litY || _fixedLowerLight;
                const float strength = lit ? lightHeight / std::sqrt(dx * dx + lightHeight * lightHeight) : 1.0f;
                if (std::abs(rgba[0] - tileColor.r * strength) > 3 ||
                    std::abs(rgba[1] - tileColor.g * strength) > 3 ||
                    std::abs(rgba[2] - tileColor.b * strength) > 3) {
                    std::fprintf(stderr, "Sprite (%d,%d), light %s: RGB (%u,%u,%u), expected strength %.3f.\n",
                                 x, y, _onRight ? "right" : "left", rgba[0], rgba[1], rgba[2], strength);
                    Director::getInstance()->end();
                    return;
                }
            }
        }
        switch (++_checkFrame) {
        case 1:
        case 3:
            pressKey(KeyCode::KEY_SPACE, _onRight);
            break;
        case 2:
        case 4:
            pressKey(KeyCode::KEY_F, _fixedLowerLight);
            break;
        case 5:
            onKeyReleased(KeyCode::KEY_B);
            break;
        default:
            std::puts("Sprite light: six centers passed with default and independent lower-row lighting.");
            pass();
        }
    }

    const bool _check;
    bool _onRight = false;
    bool _fixedLowerLight = false;
    StateComparison _comparison = StateComparison::Off;
    std::ptrdiff_t _lastBatches = -1;
    std::vector<GLubyte> _sharedFrame;
    int _checkFrame = 0;
    std::vector<Sprite*> _lowerSprites; // Owned by the scene.
    RefPtr<GLProgramState> _fixedState;
    RefPtr<GLProgramState> _defaultState;
    GLProgramState* _lightState = nullptr; // Retained by the lit Sprites.
};

} // namespace

int runSpriteLight(bool check)
{
    SpriteLightLab lab(check);
    return lab.runLab();
}
