#include "LabApplication.h"
#include "LabEntrypoints.h"

#include <cstdio>

namespace {

using namespace cocos2d;
using KeyCode = EventKeyboard::KeyCode;

class DepthLab : public LabApplication {
public:
    explicit DepthLab(bool check) : LabApplication("Cocos Sprite depth", check), _check(check) {}

private:
    bool setupScene() override
    {
        GLint depthBits = 0;
        glGetIntegerv(GL_DEPTH_BITS, &depthBits);
        if (depthBits == 0) {
            std::fprintf(stderr, "The depth experiment needs a depth buffer.\n");
            return false;
        }
        auto* director = Director::getInstance();
        director->setProjection(Director::Projection::_2D);
        director->setDepthTest(false);

        auto* texture = makeWhiteTexture();
        if (!texture) {
            std::fprintf(stderr, "Could not create the depth experiment texture.\n");
            return false;
        }
        _red = Sprite::createWithTexture(texture);
        _blue = Sprite::createWithTexture(texture);
        if (!_red || !_blue) {
            std::fprintf(stderr, "Could not create the depth experiment Sprites.\n");
            return false;
        }
        _blue->setGLProgramState(_red->getGLProgramState());

        _red->setColor(Color3B::RED);
        _red->setOpacity(255);
        _red->setPosition(300.0f, 200.0f);
        _red->setPositionZ(100.0f);
        _red->setScale(220.0f);
        _blue->setColor(Color3B::BLUE);
        _blue->setOpacity(255);
        _blue->setPosition(420.0f, 200.0f);
        _blue->setPositionZ(-100.0f);
        _blue->setScale(220.0f);
        scene()->addChild(_red, 0);
        scene()->addChild(_blue, 1);
        updateWindowTitle();
        return true;
    }

    void onKeyReleased(KeyCode key) override
    {
        if (key == KeyCode::KEY_SPACE) {
            _blueFirst = !_blueFirst;
            // Local Z order changes submission while positionZ keeps red nearer to the camera.
            scene()->reorderChild(_red, _blueFirst ? 1 : 0);
            scene()->reorderChild(_blue, _blueFirst ? 0 : 1);
            updateWindowTitle();
        } else if (key == KeyCode::KEY_D) {
            _depthEnabled = !_depthEnabled;
            Director::getInstance()->setDepthTest(_depthEnabled);
            updateWindowTitle();
        }
    }

    void updateWindowTitle()
    {
        char title[192];
        std::snprintf(title, sizeof(title),
            "Cocos Sprite depth | Alpha 255/255 | Red near, blue far | %s | Depth test/write %s | Space: submit order | D: depth",
            _blueFirst ? "blue then red" : "red then blue", _depthEnabled ? "on" : "off");
        setWindowTitle(title);
    }

    void afterDraw() override
    {
        if (_check) {
            checkOverlap();
        }
    }

    void checkOverlap()
    {
        const auto rgba = readCenterPixel();
        const bool expectRed = _depthEnabled || _blueFirst;
        const bool expectedColor = expectRed ? rgba[0] > 240 && rgba[2] < 15 : rgba[2] > 240 && rgba[0] < 15;
        if (!expectedColor) {
            std::fprintf(stderr, "Unexpected depth experiment overlap color: R=%d, B=%d (expected %s).\n",
                rgba[0], rgba[2], expectRed ? "red" : "blue");
            Director::getInstance()->end();
            return;
        }
        switch (++_checkFrame) {
        case 1:
        case 3:
            pressKey(KeyCode::KEY_SPACE, _blueFirst);
            break;
        case 2:
            pressKey(KeyCode::KEY_D, _depthEnabled);
            break;
        default:
            std::puts("Sprite depth: expected overlap color with depth on and off in both orders (PASS).");
            pass();
            break;
        }
    }

    const bool _check;
    Sprite* _red = nullptr;
    Sprite* _blue = nullptr;
    bool _blueFirst = false;
    bool _depthEnabled = false;
    int _checkFrame = 0;
};

} // namespace

int runDepth(bool check)
{
    DepthLab lab(check);
    return lab.runLab();
}
