#include "LabApplication.h"
#include "LabEntrypoints.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <vector>

namespace {

using namespace cocos2d;

const Color3B colorA(102, 203, 241);
const Color3B colorB(249, 181, 99);

class BatchingLab : public LabApplication {
public:
    explicit BatchingLab(bool check) : LabApplication("Cocos Sprite batching", check), _check(check) {}

private:
    bool setupScene() override
    {
        auto* textureA = makeWhiteTexture();
        auto* textureB = makeWhiteTexture();
        if (!textureA || !textureB) {
            std::fprintf(stderr, "Could not create the Sprite textures.\n");
            return false;
        }

        for (std::size_t i = 0; i < _sprites.size(); ++i) {
            const bool isA = i < 2;
            auto* sprite = Sprite::createWithTexture(isA ? textureA : textureB);
            if (!sprite) {
                std::fprintf(stderr, "Could not create a Sprite.\n");
                return false;
            }
            if (i > 0) {
                sprite->setGLProgramState(_sprites[0]->getGLProgramState());
            }
            sprite->setColor(isA ? colorA : colorB);
            sprite->setPosition(120.0f + 160.0f * static_cast<float>(i), 200.0f);
            sprite->setScale(100.0f);
            scene()->addChild(sprite, static_cast<int>(i));
            _sprites[i] = sprite;
        }
        return true;
    }

    void onKeyReleased(EventKeyboard::KeyCode key) override
    {
        if (key == EventKeyboard::KeyCode::KEY_SPACE) {
            _alternating = !_alternating;
            scene()->reorderChild(_sprites[1], _alternating ? 2 : 1);
            scene()->reorderChild(_sprites[2], _alternating ? 1 : 2);
            _lastBatches = -1;
        }
    }

    void afterDraw() override
    {
        auto* director = Director::getInstance();
        const auto batches = director->getRenderer()->getDrawnBatches();
        if (batches != _lastBatches) {
            char title[128];
            std::snprintf(title, sizeof(title),
                "Cocos Sprite batching | %s | Batches: %td | Space: switch | Esc: close",
                _alternating ? "A B A B" : "A A B B", static_cast<std::ptrdiff_t>(batches));
            setWindowTitle(title);
            _lastBatches = batches;
        }

        if (_check) {
            checkFrame(batches);
        }
    }

    void checkFrame(std::ptrdiff_t batches)
    {
        if (_groupedBatches < 0) {
            _groupedBatches = batches;
        } else if (_alternatingBatches < 0) {
            _alternatingBatches = batches;
        } else {
            const bool passed = _groupedBatches == 2 && _alternatingBatches == 4 && batches == 2;
            std::printf("Sprite batches: A A B B = %td, A B A B = %td, A A B B = %td (%s)\n",
                _groupedBatches, _alternatingBatches, batches, passed ? "PASS" : "FAIL");
            if (passed) {
                pass();
            } else {
                Director::getInstance()->end();
            }
            return;
        }

        pressKey(EventKeyboard::KeyCode::KEY_SPACE, _alternating);
    }

    const bool _check;
    bool _alternating = false;
    std::array<Sprite*, 4> _sprites{};
    std::ptrdiff_t _lastBatches = -1;
    std::ptrdiff_t _groupedBatches = -1;
    std::ptrdiff_t _alternatingBatches = -1;
};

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

class BatchingMeasurement : public LabApplication {
public:
    BatchingMeasurement() : LabApplication("Cocos Sprite batching measurement | Esc: cancel", true) {}

private:
    using Clock = std::chrono::steady_clock;

    bool setupScene() override
    {
        auto* textureA = makeWhiteTexture();
        auto* textureB = makeWhiteTexture();
        if (!textureA || !textureB) {
            std::fprintf(stderr, "Could not create the Sprite textures.\n");
            return false;
        }

        for (std::size_t i = 0; i < _sprites.size(); ++i) {
            const bool isA = i % 2 == 0;
            auto* sprite = Sprite::createWithTexture(isA ? textureA : textureB);
            if (!sprite) {
                std::fprintf(stderr, "Could not create a Sprite.\n");
                return false;
            }
            if (i > 0) {
                sprite->setGLProgramState(_sprites[0]->getGLProgramState());
            }
            sprite->setColor(isA ? colorA : colorB);
            sprite->setPosition(11.25f + 22.5f * static_cast<float>(i % gridSide),
                6.25f + 12.5f * static_cast<float>(i / gridSide));
            sprite->setScale(9.0f);
            scene()->addChild(sprite, measurementOrder(i, _alternating));
            _sprites[i] = sprite;
        }

        for (auto& timings : _timings) {
            timings.reserve(measurementPasses / 2 * sampleFrames);
        }
        auto* events = Director::getInstance()->getEventDispatcher();
        events->addCustomEventListener(Director::EVENT_BEFORE_DRAW, [this](EventCustom*) {
            _drawStarted = Clock::now();
        });
        return true;
    }

    void onKeyReleased(EventKeyboard::KeyCode) override {}

    void afterDraw() override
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
            _alternating = !_alternating;
            for (std::size_t i = 0; i < _sprites.size(); ++i) {
                scene()->reorderChild(_sprites[i], measurementOrder(i, _alternating));
            }
            return;
        }

        std::printf("Sprite batching measurement: %zu sprites, %zu warm-up frames and %zu samples per pass.\n",
            spriteCount, warmupFrames, sampleFrames);
        std::puts("CPU render time: scene traversal and draw submission, before buffer swap.");
        printTiming("Grouped", 2, _timings[0]);
        printTiming("Alternating", spriteCount, _timings[1]);
        pass();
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

    bool _alternating = false;
    std::array<Sprite*, spriteCount> _sprites{};
    Clock::time_point _drawStarted{};
    std::array<std::vector<double>, 2> _timings;
    std::size_t _measurementFrame = 0;
    std::size_t _measurementPass = 0;
};

} // namespace

int runBatching(BatchingMode mode)
{
    if (mode == BatchingMode::Measure) {
        BatchingMeasurement lab;
        return lab.runLab();
    }
    BatchingLab lab(mode == BatchingMode::Check);
    return lab.runLab();
}
