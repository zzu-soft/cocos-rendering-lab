# Cocos2d-x 渲染学习环境

一套独立的 Cocos2d-x 渲染学习环境，配合官方 cpp-tests 测试集、LearnOpenGL 中文文档和独立 OpenGL 示例。本地依赖安装在项目目录内，无需修改 PATH 或 `~/.cocos`。

---

## 快速开始

### 构建 Cocos2d-x 测试集

在 macOS 上使用 Xcode 和 CMake。Apple Silicon Mac 需要 Rosetta 2 来运行 x86_64 测试程序。已准备好引擎的工作区可以直接执行构建命令。以下依赖安装命令适用于首次检出。

```bash
git clone https://github.com/zzu-soft/cocos-rendering-lab.git
cd cocos-rendering-lab

git clone --depth 1 --branch cocos2d-x-3.17.2 \
  https://github.com/cocos2d/cocos2d-x.git engine/cocos2d-x
test "$(git -C engine/cocos2d-x rev-parse HEAD)" = 1528ea01d2749b4ef65e97f79cffa6135fe13c4d &&
  git -C engine/cocos2d-x apply ../../patches/cocos2d-x-3.17.2-macos.patch
```

应用补丁成功后，下载官方 `v3-deps-158` 预编译依赖并解压到引擎的 `external` 目录。

```bash
(
  set -e
  cocos_deps_tmp=$(mktemp -d)
  trap 'rm -rf "$cocos_deps_tmp"' EXIT
  curl -fsSL --retry 2 \
    https://codeload.github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/tar.gz/refs/tags/v3-deps-158 \
    -o "$cocos_deps_tmp/deps.tar.gz"
  tar -xzf "$cocos_deps_tmp/deps.tar.gz" --strip-components=1 -C engine/cocos2d-x/external
)
```

依赖安装成功后运行构建脚本。

```bash
./scripts/build.sh       # 首次构建（约 10–20 分钟，14 线程）
./scripts/run.sh         # 启动 cpp-tests（官方完整测试集）

./scripts/run.sh cpp-empty-test   # 启动空白画布，自己写实验用
```

构建产物：`engine/cocos2d-x/build/bin/cpp-tests/cpp-tests.app`

想用 Xcode 打断点单步调试：

```bash
./scripts/xcode-project.sh    # 生成 Debug 工程并打开
```

### 阅读 LearnOpenGL 中文文档

教程随项目一同检出，可从 [中文版说明](docs/LearnOpenGL-CN/README.md) 开始阅读。项目中的文档以 [LearnOpenGL-CN 上游提交 `3315608`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/commit/331560886468e28f28326429334fc48470f9c27b) 为基础。

### 在 macOS 上运行 LearnOpenGL

Apple Silicon Mac 在项目根目录执行以下命令。示例只需要 Xcode 的编译器和 SDK，以及 CMake 3.24 或更新版本。首次配置会下载 GLFW 3.4 和 GLM 1.0.1，GLAD 1 已随示例提供。

```bash
cmake -S examples/learnopengl -B examples/learnopengl/build -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build examples/learnopengl/build
./examples/learnopengl/build/hello_window --check
./examples/learnopengl/build/hello_window
./examples/learnopengl/build/hello_triangle --check
./examples/learnopengl/build/hello_triangle
./examples/learnopengl/build/lighting_colors --check
./examples/learnopengl/build/lighting_colors
```

- `hello_window` 打开深蓝绿色窗口。`--check` 在当前图形会话的隐藏窗口中检查 OpenGL 版本、Core Profile、GLAD 加载和清屏。[创建窗口](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/02%20Creating%20a%20window.md) · [你好，窗口](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/03%20Hello%20Window.md)
- `hello_triangle` 在同样的背景上用 VAO、VBO 和 GLSL 着色器绘制橙色三角形。`--check` 在隐藏窗口中绘制一帧并读取三角形和背景的像素颜色。[你好，三角形](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/04%20Hello%20Triangle.md)
- `lighting_colors` 在深灰色背景上绘制珊瑚色立方体和右上方的小白色光源。物体的片段着色器将物体颜色与光源颜色逐分量相乘。`--check` 读取背景、白光下的珊瑚色立方体、绿光下的绿色立方体，以及两帧中的白色光源像素。[光照 · 颜色](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/01%20Colors.md)

各示例窗口都支持缩放，按 Esc 或点关闭按钮退出。

---

## 目录结构

```
cocos-rendering-lab/
├── README.md              # 本文件
├── PATCHES.md             # 为适配现代 macOS 做的 7 处改动及原因（重要，本身就是学习材料）
├── docs/
│   └── LearnOpenGL-CN/    # 随项目检出的 LearnOpenGL 中文版
├── engine/
│   └── cocos2d-x/         # 单独检出的引擎、依赖及本地构建产物
├── examples/
│   └── learnopengl/       # 独立的 GLFW + GLAD 入门和光照示例
├── patches/
│   └── cocos2d-x-3.17.2-macos.patch
└── scripts/
    ├── build.sh           # 构建
    ├── run.sh             # 启动
    └── xcode-project.sh   # 生成 Xcode 工程
```

---

## 学习路径：文档 ↔ 测试场景对照

Windows 可从 [Cocos 渲染学习笔记](docs/learning/cocos-rendering.md) 启动 Sprite 合批实验、官方 `cpp-tests` 和独立 OpenGL 示例。

LearnOpenGL 讲的是**通用图形管线**，cpp-tests 是**引擎怎么封装它**。
按这个顺序对照着看，术语会一个个落地：

| LearnOpenGL 中文版章节 | 对应 cpp-tests 场景 | 要观察什么 |
|---|---|---|
| 01 OpenGL | — | 概念铺垫，直接读 |
| 03 Hello Window | `cpp-empty-test` | 最小可运行窗口，改 `AppDelegate` 看生命周期 |
| 04 Hello Triangle | `Draw primitives` | 顶点 → 三角形的原始形态 |
| 05 Shaders | `Shader` | 顶点/片元着色器、uniform 传参 |
| 06 Textures | `Texture2d` / `Sprite` | UV、采样、`Texture2D` 参数 |
| 07 Transformations | `Sprite` / `Node` | position/rotation/scale 如何变成矩阵 |
| 08 Coordinate Systems | `Sprite` + 自己写 `convertToNodeSpace` | 局部/世界坐标换算 |
| 09 Camera | `Camera 3D` | 投影、视口、多相机 mask |
| 命令与批处理 | **`Renderer`**（列表第 58 项，需滚轮下滚） | ⭐ `CustomCommand`、自动合批、draw call |
| 混合与透明 | `Texture2d` / `Sprite` | 预乘 alpha、`setBlendFunc` 的实际效果 |
| 模板/裁剪 | `ClippingNode` | 模板测试的实际用途 |
| 材质系统 | `Material system` | `GLProgramState` 与 uniform |

**最推荐先看的一个场景**：主列表里的 `Renderer` 项（不是 "New Renderer"，那是类名）。
它把"命令入队 → 排序 → 合批 → 提交 GPU"这条链路用可视化方式演示，
和你前面理解的数据形态变迁完全对应。

打开方式：启动 cpp-tests → 在列表里向下滚动（鼠标滚轮/触控板双指）到 `MultiTouch` 之后、`ReleasePool` 之前，点 `Renderer`。

---

## 环境说明

| 项目 | 值 |
|---|---|
| 引擎版本 | Cocos2d-x 3.17.2（2019 年最后稳定版） |
| 构建类型 | Release |
| CPU 架构 | **x86_64**（第三方库只有 x86_64，经 Rosetta 2 运行） |
| 部署目标 | macOS 10.15 |
| 构建系统 | CMake 3.29 + Unix Makefiles |
| 磁盘占用 | 约 1.3 GB |

### 已知限制

1. **x86_64 + Rosetta**：不是原生 arm64。渲染学习完全够用，性能损失可忽略。
   若要原生 arm64，需自行从源码编译全部第三方库（工作量很大）。
2. **音频已降级**：现代 macOS 移除了 `AudioSession` API，音频相关代码改成了空实现。
   涉及音频的测试项会**没有声音**，这是预期行为，不影响渲染。
3. **引擎兼容性补丁**：补丁处理了 7 类兼容问题，详见 `PATCHES.md`。引擎的原始文件可从上游 Git 历史查看。
4. 关闭了 js-tests / lua-tests 的构建（省一半构建时间）。

### 与现有项目的关系

- `engine/cocos2d-x` 是独立的引擎工作副本，可与其他 Cocos2d-x 版本并存。
- 构建使用 CMake，依赖下载使用 `curl` 和 `tar`，配置与产物均保存在项目目录内。

---

## 下一步建议

1. 先跑起来，滚到列表下方的 `Renderer`，进去玩一遍。
2. 阅读教程中的三角形示例，和 `Draw primitives` 场景对照着看。[你好，三角形](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/04%20Hello%20Triangle.md)
3. 用 `cpp-empty-test` 做实验：改 `AppDelegate.cpp`，加一个自己的 `Sprite`，
   打开 `director->setDisplayStats(true)` 观察 GL calls 变化。
4. 读源码三处（按顺序）：
   `cocos/2d/CCSprite.cpp` 的 `draw()` → `cocos/renderer/CCRenderCommand.h` → `cocos/renderer/CCRenderer.cpp` 的 `render()`。
