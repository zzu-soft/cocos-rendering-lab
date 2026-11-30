#!/usr/bin/env bash
# 启动测试应用
#   ./scripts/run.sh              → cpp-tests（官方完整测试集）
#   ./scripts/run.sh cpp-empty-test → 空白画布，用来自己写实验
set -euo pipefail

LAB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP_NAME="${1:-cpp-tests}"
APP_PATH="$LAB_DIR/engine/cocos2d-x/build/bin/$APP_NAME/$APP_NAME.app"

if [ ! -d "$APP_PATH" ]; then
    echo "尚未构建 $APP_NAME，先执行构建……"
    "$LAB_DIR/scripts/build.sh"
fi

echo "启动：$APP_PATH"
open "$APP_PATH"