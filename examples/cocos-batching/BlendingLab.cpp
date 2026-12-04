#include "LabApplication.h"
#include "LabEntrypoints.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>

namespace {

using namespace cocos2d;
using KeyCode = EventKeyboard::KeyCode;

class BlendingLab : public LabApplication {
public:
    explicit BlendingLab(bool check) : LabApplication("Cocos Sprite blending", check), _check(check) {}

private:
    bool setupScene() override
    {
        Director::getInstance()->setDepthTest(false);

        auto* texture = makeWhiteTexture();
        if (!texture) {
            std::fprintf(stderr, "Could not create the blending experiment texture.\n");
            return false;
        }
        _red = Sprite::createWithTexture(texture);
        _blue = Sprite::createWithTexture(texture);
        if (!_red || !_blue) {
            std::fprintf(stderr, "Could not create the blending experiment Sprites.\n");
            return false;
        }
        _blue->setGLProgramState(_red->getGLProgramState());

        _red->setColor(Color3B::RED);
        _red->setPosition(300.0f, 200.0f);
        _blue->setColor(Color3B::BLUE);
        _blue->setPosition(420.0f, 200.0f);
        for (auto* sprite : std::array<Sprite*, 2>{_red, _blue}) {
            sprite->setPositionZ(0.0f);
            sprite->setScale(220.0f);
            sprite->setOpacity(128);
        }
        setPremultiplied(false);
        scene()->addChild(_red, 0);
        scene()->addChild(_blue, 1);
        return true;
    }

    void onKeyReleased(KeyCode key) override
    {
        if (key == KeyCode::KEY_SPACE) {
            _blueFirst = !_blueFirst;
            // Local Z order controls submission while both Sprites stay at the same positionZ.
            scene()->reorderChild(_red, _blueFirst ? 1 : 0);
            scene()->reorderChild(_blue, _blueFirst ? 0 : 1);
            _lastBatches = -1;
        } else if (key == KeyCode::KEY_P) {
            setPremultiplied(!_premultiplied);
        }
    }

    void setPremultiplied(bool premultiplied)
    {
        _premultiplied = premultiplied;
        const auto blend = premultiplied ? BlendFunc::ALPHA_PREMULTIPLIED : BlendFunc::ALPHA_NON_PREMULTIPLIED;
        for (auto* sprite : std::array<Sprite*, 2>{_red, _blue}) {
            sprite->setOpacityModifyRGB(premultiplied);
            sprite->setBlendFunc(blend);
        }
        _lastBatches = -1;
    }

    void afterDraw() override
    {
        const auto batches = static_cast<std::ptrdiff_t>(Director::getInstance()->getRenderer()->getDrawnBatches());
        if (batches != _lastBatches) {
            char title[192];
            std::snprintf(title, sizeof(title),
                "Cocos Sprite blending | Alpha 128/255 | Depth off | %s | %s | Batches: %td | Space: submit order | P: alpha mode",
                _blueFirst ? "blue then red" : "red then blue",
                _premultiplied ? "premultiplied" : "straight alpha", batches);
            setWindowTitle(title);
            _lastBatches = batches;
        }
        if (_check) {
            checkOverlap(batches);
        }
    }

    void checkOverlap(std::ptrdiff_t batches)
    {
        const auto rgba = readCenterPixel();
        const bool expectedColor = _blueFirst ? rgba[0] > rgba[2] : rgba[2] > rgba[0];
        const bool comparing = _checkFrame == 1 || _checkFrame == 3;
        const bool equivalent = std::equal(rgba.begin(), rgba.begin() + 3, _reference.begin(),
            [](int current, int reference) { return std::abs(current - reference) <= 1; });
        if (batches != 1 || !expectedColor || (comparing && !equivalent)) {
            std::fprintf(stderr, "Unexpected overlap color (R=%d, B=%d) or batch count (%td).\n",
                rgba[0], rgba[2], batches);
            Director::getInstance()->end();
            return;
        }
        if (_checkFrame == 4) {
            std::puts("Sprite blending: both orders use 1 batch and match between alpha modes (PASS).");
            pass();
            return;
        }
        if (comparing) {
            pressKey(KeyCode::KEY_SPACE, _blueFirst);
        } else {
            _reference = rgba;
            pressKey(KeyCode::KEY_P, _premultiplied);
        }
        ++_checkFrame;
    }

    const bool _check;
    Sprite* _red = nullptr;
    Sprite* _blue = nullptr;
    bool _blueFirst = false;
    bool _premultiplied = false;
    std::ptrdiff_t _lastBatches = -1;
    int _checkFrame = 0;
    std::array<GLubyte, 4> _reference{};
};

} // namespace

int runBlending(bool check)
{
    BlendingLab lab(check);
    return lab.runLab();
}
