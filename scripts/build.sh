#!/usr/bin/env bash
# 构建 Cocos2d-x 学习环境（cpp-tests 官方测试集 + cpp-empty-test 空白画布）
set -euo pipefail

LAB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_DIR="$LAB_DIR/engine/cocos2d-x"
BUILD_DIR="$ENGINE_DIR/build"

if [ ! -d "$ENGINE_DIR" ]; then
    echo "找不到引擎目录：$ENGINE_DIR" >&2
    exit 1
fi

cd "$ENGINE_DIR"

# 首次构建才需要 configure；之后增量构建直接复用缓存
if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    echo "==> 首次配置（第三方库为 x86_64，需指定架构）"
    cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_ARCHITECTURES=x86_64 \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=10.15 \
        -DBUILD_TESTS=ON
fi

JOBS="$(sysctl -n hw.ncpu)"
echo "==> 开始编译（$JOBS 线程）"
cmake --build build -j"$JOBS"

echo
echo "✅ 构建完成："
echo "   $BUILD_DIR/bin/cpp-tests/cpp-tests.app"
echo "   $BUILD_DIR/bin/cpp-empty-test/cpp-empty-test.app"