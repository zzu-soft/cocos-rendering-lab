#include "LabApplication.h"
#include "platform/desktop/CCGLViewImpl-desktop.h"

#include <cstdio>

using namespace cocos2d;

LabApplication::LabApplication(const char* title, bool automated)
    : _title(title), _passed(!automated)
{
}

int LabApplication::runLab()
{
    return run() == 0 && _passed ? 0 : 1;
}

bool LabApplication::applicationDidFinishLaunching()
{
    auto* director = Director::getInstance();
    _view = GLViewImpl::createWithRect(_title, Rect(0, 0, 720, 400));
    if (!_view) {
        return false;
    }
    director->setOpenGLView(_view);
    director->setDisplayStats(false);
    director->setClearColor(Color4F(0.12f, 0.14f, 0.17f, 1.0f));
    director->setAnimationInterval(1.0 / 60.0);

    _scene = Scene::create();
    if (!_scene || !setupScene()) {
        return false;
    }

    auto* keyboard = EventListenerKeyboard::create();
    keyboard->onKeyReleased = [this, director](EventKeyboard::KeyCode key, Event*) {
        if (key == EventKeyboard::KeyCode::KEY_ESCAPE) {
            director->end();
        } else {
            onKeyReleased(key);
        }
    };
    auto* events = director->getEventDispatcher();
    events->addEventListenerWithSceneGraphPriority(keyboard, _scene);
    events->addCustomEventListener(Director::EVENT_AFTER_DRAW, [this](EventCustom*) { afterDraw(); });
    director->runWithScene(_scene);
    return true;
}

void LabApplication::applicationDidEnterBackground()
{
    Director::getInstance()->stopAnimation();
}

void LabApplication::applicationWillEnterForeground()
{
    Director::getInstance()->startAnimation();
}

void LabApplication::setWindowTitle(const char* title)
{
    glfwSetWindowTitle(_view->getWindow(), title);
}

void LabApplication::pressKey(EventKeyboard::KeyCode key, const bool& state)
{
    const bool previous = state;
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    using Key = EventKeyboard::KeyCode;
    WORD virtualKey;
    if (key == Key::KEY_SPACE) {
        virtualKey = VK_SPACE;
    } else if (key >= Key::KEY_A && key <= Key::KEY_Z) {
        virtualKey = 'A' + static_cast<int>(key) - static_cast<int>(Key::KEY_A);
    } else {
        std::fprintf(stderr, "The Sprite lab does not map test key %u to Win32.\n",
            static_cast<unsigned int>(key));
        Director::getInstance()->end();
        return;
    }
    // On Windows, exercise GLFW and Cocos just as the interactive window does.
    const auto window = _view->getWin32Window();
    const auto scanCode = MapVirtualKeyW(virtualKey, MAPVK_VK_TO_VSC);
    SendMessageW(window, WM_KEYDOWN, virtualKey, MAKELPARAM(1, scanCode));
    SendMessageW(window, WM_KEYUP, virtualKey, MAKELPARAM(1, scanCode | KF_REPEAT | KF_UP));
#else
    EventKeyboard release(key, false);
    Director::getInstance()->getEventDispatcher()->dispatchEvent(&release);
#endif
    if (state == previous) {
        std::fprintf(stderr, "The Sprite lab did not handle key release (%u).\n",
            static_cast<unsigned int>(key));
        Director::getInstance()->end();
    }
}

void LabApplication::pass()
{
    _passed = true;
    Director::getInstance()->end();
}

std::array<GLubyte, 4> LabApplication::readCenterPixel() const
{
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(_view->getWindow(), &width, &height);
    std::array<GLubyte, 4> rgba{};
    glReadPixels(width / 2, height / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    return rgba;
}

Texture2D* LabApplication::makeWhiteTexture()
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
