#include "cocos2d.h"
#include "platform/desktop/CCGLViewImpl-desktop.h"

#include <glfw3.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

using namespace cocos2d;

enum class RunMode { Interactive, Check, Measure, Blend, BlendCheck, Depth, DepthCheck };

constexpr std::size_t gridSide = 32;
constexpr std::size_t spriteCount = gridSide * gridSide;
constexpr std::size_t warmupFrames = 30;
constexpr std::size_t sampleFrames = 120;
constexpr std::size_t measurementPasses = 4;

int measurementOrder(std::size_t index, bool alternating)
{
    if (alternating) {
        return static_cast<int>(index);
    }
    return static_cast<int>(index / 2 + (index % 2) * (spriteCount / 2));
}

Texture2D* makeWhiteTexture()
{
    const unsigned char rgba[] = {255, 255, 255, 255};
    auto* texture = new Texture2D();
    if (!texture->initWithData(rgba, sizeof(rgba), Texture2D::PixelFormat::RGBA8888, 1, 1, Size(1, 1))) {
        texture->release();
        return nullptr;
    }
    texture->autorelease();
    return texture;
}

class BatchingLab : public Application {
public:
    explicit BatchingLab(RunMode mode) : _mode(mode) {}

    bool passed() const { return _mode == RunMode::Interactive || _mode == RunMode::Blend || _mode == RunMode::Depth || _passed; }

    bool applicationDidFinishLaunching() override
    {
        auto* director = Director::getInstance();
        _view = GLViewImpl::createWithRect("Cocos Sprite batching", Rect(0, 0, 720, 400));
        if (!_view) {
            return false;
        }
        director->setOpenGLView(_view);
        director->setDisplayStats(false);
        director->setClearColor(Color4F(0.12f, 0.14f, 0.17f, 1.0f));
        director->setAnimationInterval(1.0 / 60.0);

        const bool blending = isBlendLab();
        const bool depth = isDepthLab();
        const bool overlapping = blending || depth;
        const bool measuring = _mode == RunMode::Measure;
        if (depth) {
            GLint depthBits = 0;
            glGetIntegerv(GL_DEPTH_BITS, &depthBits);
            if (depthBits == 0) {
                std::fprintf(stderr, "The depth experiment needs a depth buffer.\n");
                return false;
            }
            director->setProjection(Director::Projection::_2D);
            director->setDepthTest(false);
        }
        auto* textureA = makeWhiteTexture();
        auto* textureB = overlapping ? textureA : makeWhiteTexture();
        if (!textureA || !textureB) {
            std::fprintf(stderr, "Could not create the Sprite textures.\n");
            return false;
        }

        const std::size_t count = measuring ? spriteCount : (overlapping ? 2 : 4);
        const auto colorA = overlapping ? Color3B::RED : Color3B(102, 203, 241);
        const auto colorB = overlapping ? Color3B::BLUE : Color3B(249, 181, 99);
        _scene = Scene::create();
        _sprites.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            const bool isA = measuring ? i % 2 == 0 : i < count / 2;
            auto* sprite = Sprite::createWithTexture(isA ? textureA : textureB);
            if (!sprite) {
                std::fprintf(stderr, "Could not create a Sprite.\n");
                return false;
            }
            if (i > 0) {
                sprite->setGLProgramState(_sprites[0]->getGLProgramState());
            }
            sprite->setColor(isA ? colorA : colorB);
            if (measuring) {
                sprite->setPosition(11.25f + 22.5f * static_cast<float>(i % gridSide),
                    6.25f + 12.5f * static_cast<float>(i / gridSide));
                sprite->setScale(9.0f);
            } else if (overlapping) {
                if (depth) {
                    sprite->setPositionZ(isA ? 100.0f : -100.0f);
                } else {
                    sprite->setOpacity(128);
                }
                sprite->setPosition(isA ? 300.0f : 420.0f, 200.0f);
                sprite->setScale(220.0f);
            } else {
                sprite->setPosition(120.0f + 160.0f * static_cast<float>(i), 200.0f);
                sprite->setScale(100.0f);
            }
            _sprites.push_back(sprite);
            _scene->addChild(sprite, measuring ? measurementOrder(i, false) : static_cast<int>(i));
        }
        if (blending) {
            setPremultiplied(false);
        }

        auto* keyboard = EventListenerKeyboard::create();
        keyboard->onKeyReleased = [this, director, blending, depth](EventKeyboard::KeyCode key, Event*) {
            if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
                director->end();
            } else if (key == EventKeyboard::KeyCode::KEY_SPACE && _mode != RunMode::Measure) {
                setAlternating(!_alternating);
            } else if (key == EventKeyboard::KeyCode::KEY_P && blending) {
                setPremultiplied(!_premultiplied);
            } else if (key == EventKeyboard::KeyCode::KEY_D && depth) {
                _depthTest = !_depthTest;
                director->setDepthTest(_depthTest);
                _lastBatches = -1;
            }
        };
        auto* events = director->getEventDispatcher();
        events->addEventListenerWithSceneGraphPriority(keyboard, _scene);
        if (measuring) {
            for (auto& timings : _timings) {
                timings.reserve(measurementPasses / 2 * sampleFrames);
            }
            glfwSetWindowTitle(_view->getWindow(), "Cocos Sprite batching measurement | Esc: cancel");
            events->addCustomEventListener(Director::EVENT_BEFORE_DRAW, [this](EventCustom*) {
                _drawStarted = Clock::now();
            });
            events->addCustomEventListener(Director::EVENT_AFTER_DRAW, [this](EventCustom*) { measureFrame(); });
        } else {
            events->addCustomEventListener(Director::EVENT_AFTER_DRAW, [this](EventCustom*) { observeFrame(); });
        }
        director->runWithScene(_scene);
        return true;
    }

    void applicationDidEnterBackground() override { Director::getInstance()->stopAnimation(); }
    void applicationWillEnterForeground() override { Director::getInstance()->startAnimation(); }

private:
    using Clock = std::chrono::steady_clock;

    bool isBlendLab() const { return _mode == RunMode::Blend || _mode == RunMode::BlendCheck; }
    bool isDepthLab() const { return _mode == RunMode::Depth || _mode == RunMode::DepthCheck; }

    void setAlternating(bool alternating)
    {
        _alternating = alternating;
        if (_mode == RunMode::Measure) {
            for (std::size_t i = 0; i < _sprites.size(); ++i) {
                _scene->reorderChild(_sprites[i], measurementOrder(i, alternating));
            }
            return;
        }
        const int first = _sprites.size() == 2 ? 0 : 1;
        // Swap only these two submissions. The Sprite nodes stay in place.
        _scene->reorderChild(_sprites[first], alternating ? first + 1 : first);
        _scene->reorderChild(_sprites[first + 1], alternating ? first : first + 1);
        _lastBatches = -1;
    }

    void setPremultiplied(bool premultiplied)
    {
        _premultiplied = premultiplied;
        const auto blend = premultiplied ? BlendFunc::ALPHA_PREMULTIPLIED : BlendFunc::ALPHA_NON_PREMULTIPLIED;
        for (auto* sprite : _sprites) {
            sprite->setOpacityModifyRGB(premultiplied);
            sprite->setBlendFunc(blend);
        }
        _lastBatches = -1;
    }

    void measureFrame()
    {
        const double elapsedMs = std::chrono::duration<double, std::milli>(Clock::now() - _drawStarted).count();
        if (_measurementFrame++ < warmupFrames) {
            return;
        }

        auto* director = Director::getInstance();
        const auto batches = director->getRenderer()->getDrawnBatches();
        const auto expectedBatches = static_cast<std::ptrdiff_t>(_alternating ? spriteCount : 2);
        if (batches != expectedBatches || !std::isfinite(elapsedMs) || elapsedMs <= 0.0) {
            std::fprintf(stderr, "Invalid measurement for %s: %td batches (expected %td), %.6f ms.\n",
                _alternating ? "alternating" : "grouped", static_cast<std::ptrdiff_t>(batches),
                expectedBatches, elapsedMs);
            director->end();
            return;
        }

        _timings[_alternating].push_back(elapsedMs);
        if (_measurementFrame != warmupFrames + sampleFrames) {
            return;
        }
        if (++_measurementPass < measurementPasses) {
            _measurementFrame = 0;
            setAlternating(!_alternating);
            return;
        }

        std::printf("Sprite batching measurement: %zu sprites, %zu warm-up frames and %zu samples per pass.\n",
            spriteCount, warmupFrames, sampleFrames);
        std::puts("CPU render time: scene traversal and draw submission, before buffer swap.");
        printTiming("Grouped", 2, _timings[0]);
        printTiming("Alternating", spriteCount, _timings[1]);
        _passed = true;
        director->end();
    }

    static void printTiming(const char* label, std::size_t batches, std::vector<double>& timings)
    {
        std::sort(timings.begin(), timings.end());
        const auto count = timings.size();
        const double median = (timings[(count - 1) / 2] + timings[count / 2]) / 2;
        const auto p95Index = (count * 95 + 99) / 100 - 1;
        std::printf("%s: %zu batches, %zu samples, median %.3f ms, P95 %.3f ms.\n",
            label, batches, count, median, timings[p95Index]);
    }

    void observeFrame()
    {
        auto* director = Director::getInstance();
        const auto batches = director->getRenderer()->getDrawnBatches();
        if (batches != _lastBatches) {
            char title[128];
            const char* colorOrder = _alternating ? "blue then red" : "red then blue";
            if (isDepthLab()) {
                std::snprintf(title, sizeof(title), "Cocos Sprite depth | red near | %s | %s | Space: order | D: depth",
                    colorOrder, _depthTest ? "depth on" : "depth off");
            } else if (isBlendLab()) {
                std::snprintf(title, sizeof(title), "Cocos Sprite blending | %s | %s | Batches: %td | Space: order | P: alpha",
                    colorOrder, _premultiplied ? "premultiplied" : "straight alpha", static_cast<std::ptrdiff_t>(batches));
            } else {
                std::snprintf(title, sizeof(title), "Cocos Sprite batching | %s | Batches: %td | Space: switch | Esc: close",
                    _alternating ? "A B A B" : "A A B B", static_cast<std::ptrdiff_t>(batches));
            }
            glfwSetWindowTitle(_view->getWindow(), title);
            _lastBatches = batches;
        }

        if (_mode == RunMode::BlendCheck) {
            checkBlendFrame(batches);
            return;
        }
        if (_mode == RunMode::DepthCheck) {
            checkDepthFrame();
            return;
        }
        if (_mode != RunMode::Check) {
            return;
        }
        if (_groupedBatches < 0) {
            _groupedBatches = batches;
        } else if (_alternatingBatches < 0) {
            _alternatingBatches = batches;
        } else {
            _passed = _groupedBatches == 2 && _alternatingBatches == 4 && batches == 2;
            std::printf("Sprite batches: A A B B = %td, A B A B = %td, A A B B = %td (%s)\n",
                static_cast<std::ptrdiff_t>(_groupedBatches), static_cast<std::ptrdiff_t>(_alternatingBatches),
                static_cast<std::ptrdiff_t>(batches), _passed ? "PASS" : "FAIL");
            director->end();
            return;
        }

        pressKey(VK_SPACE, _alternating);
    }

    std::array<GLubyte, 4> readOverlapPixel() const
    {
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(_view->getWindow(), &width, &height);
        std::array<GLubyte, 4> rgba{};
        glReadPixels(width / 2, height / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        return rgba;
    }

    void checkBlendFrame(ssize_t batches)
    {
        const auto rgba = readOverlapPixel();
        const bool expectedColor = _alternating ? rgba[0] > rgba[2] : rgba[2] > rgba[0];
        const bool comparing = _blendFrames == 1 || _blendFrames == 3;
        const bool equivalent = std::equal(rgba.begin(), rgba.begin() + 3, _blendReference.begin(),
            [](int current, int reference) { return std::abs(current - reference) <= 1; });
        if (batches != 1 || !expectedColor || (comparing && !equivalent)) {
            std::fprintf(stderr, "Unexpected overlap color (R=%d, B=%d) or batch count (%td).\n",
                rgba[0], rgba[2], static_cast<std::ptrdiff_t>(batches));
            Director::getInstance()->end();
            return;
        }
        if (_blendFrames == 4) {
            std::puts("Sprite blending: both orders use 1 batch and match between alpha modes (PASS).");
            _passed = true;
            Director::getInstance()->end();
            return;
        }
        if (comparing) {
            pressKey(VK_SPACE, _alternating);
        } else {
            _blendReference = rgba;
            pressKey('P', _premultiplied);
        }
        ++_blendFrames;
    }

    void checkDepthFrame()
    {
        const auto rgba = readOverlapPixel();
        const bool expectRed = _depthTest || _alternating;
        const bool expectedColor = expectRed ? rgba[0] > 240 && rgba[2] < 15 : rgba[2] > 240 && rgba[0] < 15;
        if (!expectedColor) {
            std::fprintf(stderr, "Unexpected depth experiment overlap color: R=%d, B=%d (expected %s).\n",
                rgba[0], rgba[2], expectRed ? "red" : "blue");
            Director::getInstance()->end();
            return;
        }
        switch (++_depthFrames) {
        case 1:
        case 3:
            pressKey(VK_SPACE, _alternating);
            break;
        case 2:
            pressKey('D', _depthTest);
            break;
        default:
            std::puts("Sprite depth: expected overlap color with depth on and off in both orders (PASS).");
            _passed = true;
            Director::getInstance()->end();
            break;
        }
    }

    void pressKey(WORD key, const bool& state)
    {
        const bool previous = state;
        // Exercise the same GLFW and Cocos input path as the interactive window.
        const auto window = glfwGetWin32Window(_view->getWindow());
        const auto scanCode = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
        SendMessageW(window, WM_KEYDOWN, key, MAKELPARAM(1, scanCode));
        SendMessageW(window, WM_KEYUP, key, MAKELPARAM(1, scanCode | KF_REPEAT | KF_UP));
        if (state == previous) {
            std::fprintf(stderr, "The Sprite lab did not handle key release (virtual key %u).\n",
                static_cast<unsigned int>(key));
            Director::getInstance()->end();
        }
    }

    RunMode _mode;
    bool _passed = false;
    bool _alternating = false;
    bool _premultiplied = false;
    bool _depthTest = false;
    GLViewImpl* _view = nullptr;
    Scene* _scene = nullptr;
    std::vector<Sprite*> _sprites;
    ssize_t _lastBatches = -1;
    ssize_t _groupedBatches = -1;
    ssize_t _alternatingBatches = -1;
    int _blendFrames = 0;
    int _depthFrames = 0;
    std::array<GLubyte, 4> _blendReference{};
    Clock::time_point _drawStarted{};
    std::array<std::vector<double>, 2> _timings;
    std::size_t _measurementFrame = 0;
    std::size_t _measurementPass = 0;
};

} // namespace

int main(int argc, char** argv)
{
    RunMode mode = RunMode::Interactive;
    if (argc == 2 && std::strcmp(argv[1], "--check") == 0) {
        mode = RunMode::Check;
    } else if (argc == 2 && std::strcmp(argv[1], "--measure") == 0) {
        mode = RunMode::Measure;
    } else if (argc == 2 && std::strcmp(argv[1], "--blend") == 0) {
        mode = RunMode::Blend;
    } else if (argc == 2 && std::strcmp(argv[1], "--check-blend") == 0) {
        mode = RunMode::BlendCheck;
    } else if (argc == 2 && std::strcmp(argv[1], "--depth") == 0) {
        mode = RunMode::Depth;
    } else if (argc == 2 && std::strcmp(argv[1], "--check-depth") == 0) {
        mode = RunMode::DepthCheck;
    } else if (argc > 1) {
        std::fprintf(stderr, "Usage: cocos-batching [--check | --measure | --blend | --check-blend | --depth | --check-depth]\n");
        return 1;
    }
    BatchingLab lab(mode);
    const int result = lab.run();
    return result != 0 || !lab.passed() ? 1 : 0;
}
