#pragma once

enum class BatchingMode { Interactive, Check, Measure };

int runBatching(BatchingMode mode);
int runBlending(bool check);
int runDepth(bool check);
