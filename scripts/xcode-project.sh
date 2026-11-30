#!/usr/bin/env bash
# 生成 Xcode 工程（Debug 构建，方便打断点单步调试渲染代码）
# 生成后用 Xcode 打开，选择 cpp-tests scheme 即可运行/调试
set -euo pipefail

LAB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_DIR="$LAB_DIR/engine/cocos2d-x"

cd "$ENGINE_DIR"

cmake -S . -B build-xcode -G Xcode \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_OSX_ARCHITECTURES=x86_64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=10.15 \
    -DBUILD_TESTS=ON

PROJ="$(ls -d build-xcode/*.xcodeproj 2>/dev/null | head -1)"
echo "✅ Xcode 工程已生成：$PROJ"
open "$PROJ"