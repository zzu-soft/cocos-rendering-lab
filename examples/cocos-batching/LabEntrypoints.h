#pragma once

enum class BatchingMode { Interactive, Check, Measure };

int runBatching(BatchingMode mode);
int runBlending(bool check);
int runDepth(bool check);
int runSpriteLight(bool check);
int runTransparentLight(bool check);
int runModelAttachment(bool check);
