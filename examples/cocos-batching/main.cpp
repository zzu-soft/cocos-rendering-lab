#include "LabEntrypoints.h"

#include <cstdio>
#include <cstring>

int main(int argc, char** argv)
{
    if (argc == 1) {
        return runBatching(BatchingMode::Interactive);
    }

    if (argc == 2) {
        const char* option = argv[1];
        if (std::strcmp(option, "--check") == 0) {
            return runBatching(BatchingMode::Check);
        }
        if (std::strcmp(option, "--measure") == 0) {
            return runBatching(BatchingMode::Measure);
        }
        if (std::strcmp(option, "--blend") == 0) {
            return runBlending(false);
        }
        if (std::strcmp(option, "--check-blend") == 0) {
            return runBlending(true);
        }
        if (std::strcmp(option, "--depth") == 0) {
            return runDepth(false);
        }
        if (std::strcmp(option, "--check-depth") == 0) {
            return runDepth(true);
        }
        if (std::strcmp(option, "--sprite-light") == 0) {
            return runSpriteLight(false);
        }
        if (std::strcmp(option, "--check-sprite-light") == 0) {
            return runSpriteLight(true);
        }
        if (std::strcmp(option, "--transparent-light") == 0) {
            return runTransparentLight(false);
        }
        if (std::strcmp(option, "--check-transparent-light") == 0) {
            return runTransparentLight(true);
        }
        if (std::strcmp(option, "--model-attachment") == 0) return runModelAttachment(false);
        if (std::strcmp(option, "--check-model-attachment") == 0) return runModelAttachment(true);
    }

    std::fprintf(stderr, "Usage: cocos-batching [--check | --measure | --blend | --check-blend | --depth | --check-depth | --sprite-light | --check-sprite-light | --transparent-light | --check-transparent-light | --model-attachment | --check-model-attachment]\n");
    return 1;
}
