#include "LabApplication.h"
#include "LabEntrypoints.h"

#include <array>
#include <cstdio>

namespace {
using namespace cocos2d;
using Key = EventKeyboard::KeyCode;

class ModelAttachmentLab : public LabApplication {
public:
    explicit ModelAttachmentLab(bool check) : LabApplication("Model attachment", check), _check(check) {}

private:
    bool setupScene() override
    {
        FileUtils::getInstance()->addSearchPath(LAB_MODEL_RESOURCES);
        Director::getInstance()->setDepthTest(true);
        const char* model = "Sprite3DTest/orc.c3b";
        _animation = Animation3D::create(model);
        if (!_animation.get()) return false;
        for (size_t i = 0; i < _actors.size(); ++i) {
            auto* actor = Sprite3D::create(model);
            auto* axe = Sprite3D::create("Sprite3DTest/axe.c3b");
            if (!actor || !axe) return false;
            auto* hand = actor->getAttachNode("Bip001 R Hand");
            if (!hand) return false;
            actor->setScale(9.0f);
            actor->setRotation3D(Vec3(0, 180, 0));
            actor->setPosition(i == 0 ? 185.0f : 535.0f, 105.0f);
            scene()->addChild(actor);
            auto* mount = Node::create();
            if (i == 0) actor->addChild(mount);
            else hand->addChild(mount);
            mount->addChild(axe);
            _actors[i] = actor;
            _hands[i] = hand;
            _mounts[i] = mount;
        }
        _mounts[0]->setNodeToParentTransform(_hands[0]->getNodeToParentTransform());
        updateTitle();
        return true;
    }

    void updateTitle()
    {
        setWindowTitle(_paused ? "Model attachment | Left: root | Right: hand | Space: resume"
                               : "Model attachment | Left: root | Right: hand | Space: pause");
    }

    void onKeyReleased(Key key) override
    {
        if (key != Key::KEY_SPACE) return;
        _paused = !_paused;
        for (auto* actor : _actors) {
            if (_paused) actor->pause();
            else actor->resume();
        }
        updateTitle();
    }

    float gripError(size_t i) const
    {
        Vec3 hand, grip;
        _hands[i]->getNodeToWorldTransform().transformPoint(Vec3::ZERO, &hand);
        _mounts[i]->getNodeToWorldTransform().transformPoint(Vec3::ZERO, &grip);
        return hand.distance(grip);
    }

    void afterDraw() override
    {
        if (!_started) {
            if (_check && (gripError(0) > 0.01f || gripError(1) > 0.01f)) {
                std::fputs("Initial weapon mounts did not align with both hands.\n", stderr);
                Director::getInstance()->end();
                return;
            }
            for (auto* actor : _actors) {
                actor->runAction(RepeatForever::create(Animate3D::create(_animation)));
            }
            _started = true;
            return;
        }
        if (!_check) return;
        const float left = gripError(0), right = gripError(1);
        if (right > 0.01f || ++_frames > 240) {
            std::fprintf(stderr, "Attachment check failed: left %.2f, right %.2f.\n", left, right);
            Director::getInstance()->end();
        } else if (left > 10.0f) {
            std::printf("Both mounts initially aligned. Animated grip error: left %.2f, right %.2f world units.\n", left, right);
            pass();
        }
    }

    const bool _check;
    bool _started = false;
    bool _paused = false;
    int _frames = 0;
    RefPtr<Animation3D> _animation;
    std::array<Sprite3D*, 2> _actors{};
    std::array<AttachNode*, 2> _hands{};
    std::array<Node*, 2> _mounts{};
};
} // namespace

int runModelAttachment(bool check)
{
    ModelAttachmentLab lab(check);
    return lab.runLab();
}
