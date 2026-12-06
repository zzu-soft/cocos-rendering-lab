# Cocos2d-x 渲染学习环境

一套独立的 Cocos2d-x 渲染学习环境，配合官方 cpp-tests 测试集、LearnOpenGL 中文文档和独立 OpenGL 示例。引擎依赖和构建产物保存在项目目录内。

---

## 快速开始

安装 Git、CMake 3.24 或更新版本，以及当前系统的 C++ 工具链。

换电脑继续当前的动画实验时，打开[学习笔记的续做入口](docs/learning/cocos-rendering.md#继续学习)，里面有启动命令、观察点和下一个动作混合示例。

| 系统 | 工具链 | 实验构建架构 |
| --- | --- | --- |
| macOS | Xcode，构建 `cpp-tests` 需要完整 Xcode | Cocos 为 x86_64，Apple Silicon 需要 Rosetta 2。LearnOpenGL 使用本机原生架构 |
| Windows | Visual Studio 2022 的「使用 C++ 的桌面开发」和 Windows SDK | Cocos 为 Win32，LearnOpenGL 为 x64 |

在 macOS 终端和 Windows PowerShell 中执行同一套命令。已检出仓库时，从仓库根目录运行最后一行即可打开深度实验。

```console
git clone https://github.com/zzu-soft/cocos-rendering-lab.git
cd cocos-rendering-lab
cmake -P scripts/rendering-lab.cmake -- depth
```

合批、混合和深度实验共用 `cocos-batching`。首次启动 Sprite 实验会联网准备依赖并编译 Cocos，之后增量构建并只打开指定实验。交互实验占用当前终端，关闭窗口后返回。

| 命令 | 初始场景与操作 |
| --- | --- |
| `cmake -P scripts/rendering-lab.cmake -- batching` | 四个不重叠 Sprite，初始按纹理分组。按空格切换绘制顺序，观察批次 |
| `cmake -P scripts/rendering-lab.cmake -- batching-measure` | 1,024 个 Sprite，程序自动在分组和交替顺序间切换，打印采样结果后退出 |
| `cmake -P scripts/rendering-lab.cmake -- blending` | 两个半透明 Sprite，初始使用非预乘 Alpha，深度关闭。空格换序，P 切换 Alpha 模式 |
| `cmake -P scripts/rendering-lab.cmake -- depth` | 两个不透明 Sprite，红近蓝远，深度初始关闭。空格换序，D 同时切换深度测试和深度写入 |
| `cmake -P scripts/rendering-lab.cmake -- sprite-light` | 空格移动上排灯，F 切换下排固定右灯，B 对比共享或复制相同 state 时的绘制批次 |
| `cmake -P scripts/rendering-lab.cmake -- transparent-light` | 按 1 至 4 比较半透明精灵按原顺序、按材质分组、用顶点色或绕序选灯时的叠色与批次 |
| `cmake -P scripts/rendering-lab.cmake -- model-attachment` | 两个兽人播放相同动画，对照角色根节点与右手骨骼挂接的武器，空格暂停 |
| `cmake -P scripts/rendering-lab.cmake -- cpp-tests` | 打开 Cocos 官方测试集，从场景列表选择测试 |
| `cmake -P scripts/rendering-lab.cmake -- hello_window` | 打开深蓝绿色窗口，观察清屏 |
| `cmake -P scripts/rendering-lab.cmake -- hello_triangle` | 在同样的背景上用 VAO、VBO 和 GLSL 绘制橙色三角形 |
| `cmake -P scripts/rendering-lab.cmake -- lighting_colors` | 显示珊瑚色立方体和右上方的小白色光源 |

Sprite 实验和 LearnOpenGL 示例均可按 Esc 退出。可以提前构建全部程序，也可以在当前图形会话运行自动自检。

```console
cmake -P scripts/rendering-lab.cmake -- setup
cmake -P scripts/rendering-lab.cmake -- build
cmake -P scripts/rendering-lab.cmake -- check
```

`setup` 和 `build` 都会准备依赖并构建全部程序。`check` 运行三个 LearnOpenGL 示例，以及合批、混合、深度、Sprite 光照、透明精灵选灯和模型挂点共六个 Cocos 实验的自检。原 Windows PowerShell 入口 `scripts/rendering-lab.ps1` 会转发到同一个 CMake 脚本。

### 在 macOS 上用 Xcode 调试官方测试集

完成 `setup` 后，可以生成并打开官方测试集的 Debug 工程。

```console
./scripts/xcode-project.sh
```

### 阅读 LearnOpenGL 中文文档

教程随项目一同检出，可从 [中文版说明](docs/LearnOpenGL-CN/README.md) 开始阅读。项目中的文档以 [LearnOpenGL-CN 上游提交 `3315608`](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/commit/331560886468e28f28326429334fc48470f9c27b) 为基础。

LearnOpenGL 示例首次构建会下载 GLFW 3.4 和 GLM 1.0.1，GLAD 1 已随示例提供。自检在隐藏窗口中运行。

- `hello_window` 检查 OpenGL 版本、Core Profile、GLAD 加载和清屏。[创建窗口](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/02%20Creating%20a%20window.md) · [你好，窗口](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/03%20Hello%20Window.md)
- `hello_triangle` 绘制一帧并读取三角形和背景的像素颜色。[你好，三角形](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/04%20Hello%20Triangle.md)
- `lighting_colors` 用片段着色器将物体颜色与光源颜色逐分量相乘。自检读取背景、白光下的珊瑚色立方体、绿光下的绿色立方体，以及两帧中的白色光源像素。[光照 · 颜色](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/02%20Lighting/01%20Colors.md)

---

## 目录结构

```
cocos-rendering-lab/
├── README.md              # 本文件
├── PATCHES.md             # 为适配现代 macOS 做的 7 处改动及原因（重要，本身就是学习材料）
├── docs/
│   ├── LearnOpenGL-CN/    # 随项目检出的 LearnOpenGL 中文版
│   └── learning/          # Cocos 渲染学习笔记
├── engine/
│   └── cocos2d-x/         # 单独检出的引擎、依赖及本地构建产物
├── examples/
│   ├── cocos-batching/    # Sprite 合批、混合和深度实验
│   └── learnopengl/       # 独立的 GLFW + GLAD 入门和光照示例
├── patches/
│   └── cocos2d-x-3.17.2-macos.patch
└── scripts/
    ├── rendering-lab.cmake  # macOS 和 Windows 统一入口
    ├── rendering-lab.ps1    # Windows 旧入口转发
    └── xcode-project.sh     # 生成 Xcode 工程
```

---

## 学习路径：文档 ↔ 测试场景对照

macOS 和 Windows 共用 Sprite 实验步骤，见 [Cocos 渲染学习笔记](docs/learning/cocos-rendering.md)。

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

- 统一入口以 Release 配置构建 Cocos2d-x 3.17.2 和独立 OpenGL 示例。macOS 上 Cocos 的部署目标为 macOS 10.15。
- `engine/cocos2d-x` 是独立的引擎工作副本，可与其他 Cocos2d-x 版本并存。macOS 使用项目的兼容性补丁，其中的音频降级会让部分官方测试静音。 [补丁记录](PATCHES.md)

---

## 下一步建议

1. 先跑起来，滚到列表下方的 `Renderer`，进去玩一遍。
2. 阅读教程中的三角形示例，和 `Draw primitives` 场景对照着看。[你好，三角形](https://github.com/LearnOpenGL-CN/LearnOpenGL-CN/blob/331560886468e28f28326429334fc48470f9c27b/docs/01%20Getting%20started/04%20Hello%20Triangle.md)
3. 用 `cpp-empty-test` 做实验：改 `AppDelegate.cpp`，加一个自己的 `Sprite`，
   打开 `director->setDisplayStats(true)` 观察 GL calls 变化。
4. 读源码三处（按顺序）：
   `cocos/2d/CCSprite.cpp` 的 `draw()` → `cocos/renderer/CCRenderCommand.h` → `cocos/renderer/CCRenderer.cpp` 的 `render()`。
