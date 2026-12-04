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
    }

    std::fprintf(stderr, "Usage: cocos-batching [--check | --measure | --blend | --check-blend | --depth | --check-depth]\n");
    return 1;
}
