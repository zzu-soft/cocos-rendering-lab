#pragma once

#include "cocos2d.h"

#include <array>

class LabApplication : public cocos2d::Application {
public:
    int runLab();

protected:
    LabApplication(const char* title, bool automated);

    virtual bool setupScene() = 0;
    virtual void onKeyReleased(cocos2d::EventKeyboard::KeyCode key) = 0;
    virtual void afterDraw() = 0;

    cocos2d::Scene* scene() const { return _scene; }
    void setWindowTitle(const char* title);
    void pressKey(cocos2d::EventKeyboard::KeyCode key, const bool& state);
    void pass();
    std::array<GLubyte, 4> readCenterPixel() const;
    static cocos2d::Texture2D* makeWhiteTexture();

private:
    bool applicationDidFinishLaunching() override;
    void applicationDidEnterBackground() override;
    void applicationWillEnterForeground() override;

    const char* _title;
    bool _passed;
    cocos2d::GLViewImpl* _view = nullptr;
    cocos2d::Scene* _scene = nullptr;
};
