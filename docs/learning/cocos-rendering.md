# Cocos 渲染学习笔记

## 继续学习

**当前进度（2026-12-06）**　3D 骨骼动画原理已复盘到动作混合。学习者已能区分“骨骼听哪段动作”和“顶点跟哪根骨骼”，并用淡入淡出、制作时按区域刷权重解释了两种权重的来源。[从模型加载到骨骼挂点](#12-模型加载与骨骼挂点) · [跑步时挥斧](#跑步时挥斧肩骨这一帧听谁的)

**已完成**　[合批耗时判断](#合批耗时判断)、[半透明 Sprite 的绘制顺序](#02-半透明-sprite-的绘制顺序)、[预乘 Alpha 与混合因子的配对](#预乘-alpha-对照)、[深度测试与绘制顺序](#03-深度测试与绘制顺序)。

**换电脑续做（2026-12-07）**　新电脑先安装 Git、CMake 和对应的 C++ 工具链，然后执行下面三行。已经检出的仓库可先运行 `git pull --ff-only`，再执行最后一行。首次运行会下载固定版本的引擎和依赖并构建实验。[Windows 与 macOS 工具链](../../README.md#快速开始)

```console
git clone https://github.com/zzu-soft/cocos-rendering-lab.git
cd cocos-rendering-lab
cmake -P scripts/rendering-lab.cmake -- model-attachment
```

窗口里按空格暂停，比较同一动画姿势下两侧斧柄和右手的位置。接下来要实际观察动作混合，可将命令末尾换成 `cpp-tests`，进入 **Node: Sprite3D → Animate3DTest**（场景标题 **Testing Animate3D**），点游动的海龟，观察游泳与受击的交接。这个例子演示全身动作过渡；上半身挥斧遮罩目前只做了设计推演。[官方对照源码](../../engine/cocos2d-x/tests/cpp-tests/Classes/Sprite3DTest/Sprite3DTest.cpp)

复习两个重叠方块实验时，把命令末尾的 `model-attachment` 换成下表对应的入口。空格交换节点的 `localZOrder`，也就是本例的提交顺序。方块的颜色和空间坐标 `positionZ` 固定。

| 入口 | Sprite 不透明度 | 空间 Z | 初始状态与开关 |
| --- | --- | --- | --- |
| `blending` | 两个都是 128 / 255 | 两个都是 0 | 初始非预乘，**P** 切换预乘与非预乘，深度测试关闭 |
| `depth` | 两个都是 255 / 255 | 红色 +100，蓝色 −100 | 深度初始关闭，**D** 同时切换深度测试和深度写入 |

## 从启动到呈现的阶段复盘

**2026-12-06 · 口述与源码核对**　这次从 Android 如何驱动一帧讲起，串起了场景更新、收集绘制命令、合批、GPU 绘制和呈现。Android 启动顺序按 Cocos2d-x 3.17.2 的源码核对；桌面实验的运行结果分别记在各实验下。

```text
首次启动   Android GLSurfaceView 的 GL 线程回调 onSurfaceCreated → nativeInit
           → 创建 GLViewImpl 并交给 Director → 应用启动 → Lua 模板执行 main.lua
每帧 CPU   onDrawFrame → nativeRender → Director::mainLoop → Scheduler 更新动作和业务状态
           → 遍历场景，按需更新节点变换 → Sprite::draw 收集命令 → Renderer 合批，每批发出 glDrawElements
一次绘制   取顶点属性 → 顶点着色器输出裁剪坐标 → 图元装配 → 裁剪图元 → 透视除法得到 NDC
           → 视口变换得到窗口坐标 → 光栅化生成片段 → 片段着色 → 按状态做深度测试、混合并写入颜色
帧末呈现   各批绘制已发出 → Android GLSurfaceView 在绘制回调返回后通过 EGL 交换缓冲 → 系统呈现
```

口述时容易放错的是**视口变换的位置**和**三处提交各自的对象**。先装配才能知道哪两点之间有边，裁剪时才能求出边界交点。留下的顶点才做透视除法和视口变换。`Sprite::draw()` 把命令交给 Cocos，`glDrawElements()` 把一批绘制交给图形驱动，帧末交换缓冲把这一帧交给窗口系统。Android 的 View 提供绘制表面，OpenGL 的 viewport 定义 NDC 要映射到的矩形。[Android 回调](../../engine/cocos2d-x/cocos/platform/android/java/src/org/cocos2dx/lib/Cocos2dxRenderer.java) · [三角形批次](../../engine/cocos2d-x/cocos/renderer/CCRenderer.cpp) · [Android 交换缓冲接口](../../engine/cocos2d-x/cocos/platform/android/CCGLViewImpl-android.cpp)

| 当时卡住的问题 | 用来重新推导的例子 |
| --- | --- |
| 裁剪坐标里的 `x = 2` 怎么读？ | 水平视野 90°、点在中轴右侧 2 个单位时，前向深度从 2 变为 4，该截面的可见半宽也从 2 变为 4。点从右边缘移到右半幅中点。先想“横向偏移占半宽多少”，再写 `x_ndc = x_clip / w_clip`。 |
| 有了顶点，什么时候成为三角形？ | Cocos 的普通矩形 Sprite 有 4 个顶点。索引 `0,1,2,3,2,1` 决定引用顺序，`GL_TRIANGLES` 让每三个引用组成一个三角形。若一个角越界，交点处要插值出新顶点的属性。 |
| 一个片段里有几个像素的位置？ | 按单采样理解，一个三角形覆盖相邻两个像素中心，会为这两个位置分别生成片段，每份有自己的窗口位置、深度和插值后的 UV。两个三角形也可以给同一个像素位置各产生一份片段。 |

**巩固顺序**　深度与提交顺序对照已完成。接着用现有 `hello_triangle` 的三个顶点，手算它们在整个视口中的窗口坐标，预测中心和左下方取样点的颜色，与示例的读像素检查核对。若对裁剪仍不确定，再尝试只把最上方顶点移过上边界，先画出预期保留的形状再运行。这一变体留待后续练习。[三角形示例与两处像素检查](../../examples/learnopengl/hello_triangle.cpp)

## 01 Sprite 合批与绘制顺序

### 合批耗时判断

**用户判断（2026-12-04）**　这里约 1,000 次绘制提交的差异也就约 0.2 ms，影响不大，可以暂不优化。最近一次，分组后中位数少了 0.198 ms，P95 少了 0.178 ms。结论适用于本机的受控场景，生产环境可以用目标设备和真实慢帧重新衡量。

要复跑耗时对照，在仓库根目录运行以下命令。程序自动切换两种顺序、采样并打印结果，约 10 秒。

```console
cmake -P scripts/rendering-lab.cmake -- batching-measure
```

下表由助手在本机测得。1,024 个 Sprite 的位置、颜色和三角形数量固定，只改绘制顺序。

| 绘制顺序 | 每帧批次 | CPU 渲染耗时中位数 | CPU 渲染耗时 P95 |
| --- | ---: | ---: | ---: |
| 按纹理分组 | 2 | 0.384 ms | 0.502 ms |
| 两种纹理交替 | 1,024 | 0.582 ms | 0.680 ms |

计时包含 CPU 上的场景遍历和绘制提交，到交换缓冲区之前结束。P95 表示约 95% 的样本不超过这个耗时。

<details>
<summary>查看采样方法与复跑结果</summary>

助手于 2026-12-04 在 Windows 11、Win32 Release、Cocos2d-x 3.17.2 下运行。设备为 i7-13700K 和 RTX 4070 Ti，实验视图为 720 × 400，Sprite 互不重叠。程序按「分组 → 交替 → 分组 → 交替」采样，每轮预热 30 帧，采 120 帧，每种顺序共 240 帧。批次由 Renderer 统计，CPU 耗时由 `steady_clock` 在 `EVENT_BEFORE_DRAW` 与 `EVENT_AFTER_DRAW` 之间测得，P95 从排序后的样本取第 228 个值。

上表是第二次运行。第一次运行同样是 2 批与 1,024 批，分组的中位数和 P95 分别是 0.442 ms 与 0.629 ms，交替绘制分别是 0.634 ms 与 0.766 ms。两次耗时都下降了，幅度随运行变化。GPU 耗时和从一帧到下一帧的总用时需要另测。[实验源码](../../examples/cocos-batching/BatchingLab.cpp)

</details>

### 复习合批原理

| 绘制顺序 | 怎么切批 | 实测 |
| --- | --- | ---: |
| `A A B B` | `[A A] [B B]` | 2 批 |
| `A B A B` | `[A] [B] [A] [B]` | 4 批 |

Cocos2d-x 3.17.2 按既定绘制顺序处理这段三角形命令。相邻命令的材质 ID 相同就能合批。A、B 都是纯白纹理，但各有自己的纹理 ID，所以换纹理会开新批。精灵自己的颜色和 UV 随顶点传给 GPU。

**自测**　保持 `A B A B` 的顺序，把两张图片放在同一图集里，其他绘制状态兼容时会得到几批？GPU 怎样区分图集里的两张图？

<details>
<summary>查看自测答案</summary>

这四条命令可以合成一批。图集只需绑定一次，每个 Sprite 的 UV 选取各自的图片区域。

</details>

<details>
<summary>查看四个 Sprite 的复现步骤与源码</summary>

在仓库根目录运行 `cmake -P scripts/rendering-lab.cmake -- batching`，按两次空格，在窗口标题看到 `2 → 4 → 2`，按 Esc 退出。程序只交换中间两个 Sprite 的绘制顺序。四个色块互不重叠，位置和颜色保持一致。助手在 Windows 11、Win32 Release 上跑通了自检，自检通过 Windows 键盘消息、GLFW 和 Cocos 事件触发同样的切换。[实验源码](../../examples/cocos-batching/BatchingLab.cpp)

`Sprite::draw()` 把三角形命令交给 Renderer。材质 ID 包含纹理 ID、混合因子和 `GLProgramState`。Renderer 顺序扫描命令，为每批发出一次 `glDrawElements()`。这就是这里统计的 Draw Call。[Sprite::draw](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/2d/CCSprite.cpp#L1052) · [材质 ID](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCTrianglesCommand.cpp#L88) · [合批与绘制](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCRenderer.cpp#L731)

- **纹理像素**在创建 `Texture2D` 时通过 `glTexImage2D` 交给 OpenGL。一般图片先在 CPU 内存里解码，这个实验直接用内存中的一个纯白像素。每批绘制前，Cocos 把对应纹理绑定到纹理单元 0。内置片元着色器的 `CC_Texture0` 是值为 `0` 的 `sampler2D` uniform，GPU 由此找到纹理，再按 UV 取颜色。[纹理上传](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCTexture2D.cpp#L683) · [采样器设置](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCGLProgram.cpp#L588) · [片元着色器](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/ccShader_PositionTextureColor_noMVP.frag#L36)
- **顶点与索引**在每帧合批后写进 Renderer 初始化时准备的 OpenGL 缓冲区。每个矩形 Sprite 有 4 个顶点和 6 个索引，顶点带着位置、颜色和 UV。GPU 执行绘制时读取这些数据。[缓冲区初始化](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCRenderer.cpp#L248) · [几何数据上传](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCRenderer.cpp#L792)

</details>

<details>
<summary>查看真实场景的判断方法与帧预算示例</summary>

先看目标帧预算和瓶颈。60 FPS 对应每帧约 16.67 ms。再固定设备、构建配置、分辨率和操作，只改图集或能安全调整的绘制顺序。在画面一致的前提下，对比批次、CPU/GPU 帧耗时和慢帧。实际收益超过改动、验画面与维护成本时，优化就值得做。

**假设示例**　CPU 每帧从 18.2 ms 降到 15.9 ms，其中渲染提交从 5.0 ms 降到 2.7 ms，GPU 保持 10.0 ms。省下的 2.3 ms 让 CPU 回到 60 FPS 的帧预算内。如果 GPU 每帧需要 20 ms，同样省下 2.3 ms CPU 时间，帧率仍受 GPU 限制。

</details>

## 02 半透明 Sprite 的绘制顺序

**用户观察（2026-12-04）**　先红后蓝时，重叠区呈紫色。交换层级、先蓝后红时，重叠区呈粉色。最初的直觉是两种颜色直接相加，交换顺序应当得到相同结果。

**用户复盘**　对照计算后已理解，颜色差异来自这种混合方式的计算规则。

**解释**　实验使用非预乘 Alpha 混合，源因子是 `GL_SRC_ALPHA`，目标因子是 `GL_ONE_MINUS_SRC_ALPHA`。新画的片元占 `α`，当前位置已经画好的颜色占 `1 − α`。两个 Sprite 的不透明度都是 `128 / 255 ≈ 0.5`。先画的颜色先拿到约 50% 权重，再和背景一起被第二次混合乘以约 0.5。[Cocos 的混合因子](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/base/ccTypes.cpp#L319) · [混合原理](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/03 Blending.md>)

| 绘制顺序 | 重叠区的近似权重 | 用户观察 |
| --- | --- | --- |
| 先红后蓝 | 红 25%，蓝 50%，背景 25% | 偏蓝的紫色 |
| 先蓝后红 | 红 50%，蓝 25%，背景 25% | 偏红的粉紫 |

**自检证据**　助手通过 `--check-blend` 切换顺序并读取重叠区中心像素，两种顺序均为 1 批。一个 Draw Call 可以画多个 Sprite，也可以保留它们在这一批里的先后顺序。[实验源码](../../examples/cocos-batching/BlendingLab.cpp)

<details>
<summary>复现红蓝方块的顺序切换</summary>

在仓库根目录运行 `cmake -P scripts/rendering-lab.cmake -- blending`。实验从非预乘 Alpha、深度关闭开始。按空格交换顺序，观察重叠区和标题里的 `Batches`。按 P 切换 Alpha 模式，按 Esc 退出。

</details>

### 预乘 Alpha 对照

按 **P** 时，Cocos 同步切换源 RGB 的表示与 `BlendFunc`。方块颜色、Alpha、位置和绘制顺序保持一致。先观察重叠区，再选另一种绘制顺序复核。比较 Alpha 表示时只按 **P**，用空格调整另一轮的绘制顺序。

**用户判断**　非预乘的乘法在片元输出与缓冲区原有颜色混合时发生。预乘可以提前到加载纹理时，Sprite 的透明度变化也要同步更新预乘后的 RGB。

**本实验的实现**　使用同一张不透明白纹理。预乘模式下，`Sprite::updateColor()` 从保存的 Sprite 颜色取 RGB，用当前不透明度重新计算顶点 RGB。`setOpacity()` 会触发这次更新，两种模式都复用同一张纹理。带透明通道的图片也可以在加载阶段预乘纹素 RGB，这是另一个处理位置。[PNG 加载](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/platform/CCImage.cpp#L1147) · [Sprite 的顶点颜色更新](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/2d/CCSprite.cpp#L1505)

<details>
<summary>查看自检与计算</summary>

助手用 `check` 验证了两种绘制顺序。每种顺序中，预乘与非预乘的中心像素 RGB 各通道差值均在一个 8 位色阶内，批次均为 1。

- 非预乘用 `GL_SRC_ALPHA` 作源因子，混合时计算 `源 RGB × α`。
- 预乘的源 RGB 在混合前已乘过 `α`，所以源因子用 `GL_ONE`。两种写法的目标因子都是 `GL_ONE_MINUS_SRC_ALPHA`，因此对 RGB 的加权结果相同。[Cocos 的混合因子](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/base/ccTypes.cpp#L318) · [实验源码](../../examples/cocos-batching/BlendingLab.cpp)

</details>

**谁来设置混合因子**　普通 `Sprite` 设置新纹理时，`updateBlendFunc()` 会读取纹理的 `hasPremultipliedAlpha()`，自动配对混合因子和顶点颜色的透明度处理。本实验按 **P** 复用同一张纹理，所以实验函数显式调用 `setOpacityModifyRGB()` 和 `setBlendFunc()`，同步切换两边。直接调用 `setBlendFunc(BlendFunc::ALPHA_PREMULTIPLIED)` 时，源与目标因子已经包含在这个常量里。[Sprite 的默认配对](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/2d/CCSprite.cpp#L1697) · [实验切换函数](../../examples/cocos-batching/BlendingLab.cpp)

### 预乘数据配错混合因子

**对照结论**　纯红色、Alpha 为 0.5、黑色背景时，正确用 `GL_ONE` 得到红通道 0.5，误用 `GL_SRC_ALPHA` 会再乘一次 0.5，得到 0.25。混合因子也决定颜色怎么和背景合成。

**学习进度（2026-12-04）**　已讨论预乘数据在哪一步生成、Sprite 透明度改变时如何更新 RGB，以及哪些 Cocos 接口会自动配好混合因子。按 **P** 的实验配置和普通 Sprite 的默认配置由助手对照源码确认。

## 03 深度测试与绘制顺序

**已完成（2026-12-06）**　四种预测均与实测相符。学习者的复盘是“都开启时，先渲染蓝色，会被盖住，后渲染蓝色会画不上去。”红块始终更靠近近裁剪面。蓝块先画时，红块通过深度测试并覆盖蓝色。红块先画时，蓝块在重叠处测试失败，原来的红色得以保留。

运行 `cmake -P scripts/rendering-lab.cmake -- depth`。实验用两个不透明 Sprite，深度测试和深度写入初始均关闭。沿观察方向，红色方块在前，蓝色方块在后，重叠位置和前后关系固定。标题里的 `red then blue` / `blue then red` 表示先后提交的顺序。

| 操作 | 改变的量 |
| --- | --- |
| 空格 | 交换两个 Sprite 的提交顺序 |
| D | 切换 Cocos 2D 的深度开关，本例同时切换深度测试和深度写入 |
| Esc | 退出 |

| 操作后的状态 | 深度测试与写入 | 提交顺序 | 我的预测 | 中心实见颜色 |
| --- | --- | --- | --- | --- |
| 初始 | 关 | 红 → 蓝 | 蓝色。深度测试关闭，后画的蓝块能覆盖红块。 | 蓝色（助手观察窗口） |
| 空格 | 关 | 蓝 → 红 | 红色。红块的“层级”更高（此处指 `localZOrder`），所以后画。 | 红色（助手观察窗口） |
| D | 开 | 蓝 → 红 | 红色 | 红色（助手读取中心像素，RGB 255、0、0） |
| 再按空格 | 开 | 红 → 蓝 | 红色 | 红色（助手读取中心像素，RGB 255、0、0） |

**完成标准**　对照预测与实见颜色，解释同样交换一次提交顺序，为什么在两种深度状态下结果不同。说明空格和 D 分别改了什么，以及整个过程中哪个方块始终更靠近近裁剪面。

### 正交投影下，深度从哪里来？

本实验显式选择 `Projection::_2D`。想象红蓝方块的中心有相同的 X、Y，只沿着相机的观察方向分开。正交投影下，它们在屏幕上的轮廓会完全重合，GPU 仍会给两个方块的片段分别算出深度。深度表示片段在近、远裁剪面之间的位置，近端对应 0，远端对应 1。

**“近端在 +1024”是什么意思？** 把正交相机的可见范围想成一个盒子，前后两面平行于屏幕，就是近、远裁剪面。“在 +1024”指前面上每一点的 Z 坐标都是 +1024。Cocos 的这台 2D 相机位于原点，朝 −Z 看，引擎给它设定的盒子跨过原点。从近裁剪面沿观察方向依次经过红块（+100）、原点所在的平面（0）、蓝块（−100），最后到达远裁剪面（−1024）。超出这两面之间 Z 范围的部分会被裁掉。

**怎样从 `positionZ` 算出深度？** 先找相机的近端和远端。本例换算到相机空间，近端在 `z = +1024`，远端在 `z = −1024`。正交投影下，深度等于从近端走到方块的距离除以全程。全程是 `1024 − (−1024) = 2048`。走到 `z = 0` 正好走了一半，所以这里的深度是 `0.5`。[默认相机](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/2d/CCCamera.cpp#L192-L211) · [正交矩阵](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/math/Mat4.cpp#L140-L156)

| 方块 | 从近端走了多远 | 占全程的比例（深度） |
| --- | --- | --- |
| 红块 `z = +100` | `1024 − 100 = 924` | `924 / 2048 ≈ 0.451` |
| 蓝块 `z = −100` | `1024 − (−100) = 1124` | `1124 / 2048 ≈ 0.549` |

预测遮挡时，只要知道红块更靠近近端，就能判断它的深度值更小。空格改变 `localZOrder`，只交换这两个值抵达深度测试的先后顺序。[实验配置](../../examples/cocos-batching/DepthLab.cpp)

### 片段会被丢弃，为什么还要写入深度？

看重叠处的一个像素。颜色缓冲保存它的颜色，深度缓冲保存这个位置用于下次比较的深度值。本例每帧把深度清为 1.0，越近的片段深度值越小。深度测试读取已存值，按 `新深度 ≤ 已存深度` 判断。失败的片段不更新该位置的颜色或深度。通过的片段可以更新颜色，且在深度写入开启时，把自己的深度也存下来。

例如，假设先画深度 0.4 的片段，再画 0.7 的片段，两次都开启深度测试。开启写入时，第一个通过后存下 0.4，第二个与 0.4 比较，失败。关闭写入时，第一个仍能画出颜色，深度却保留清除值 1.0，第二个与 1.0 比较，也能通过。这些数值仅用于推演。[比较函数](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCRenderer.cpp#L685-L694) · [2D 队列的写入开关](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCRenderer.cpp#L560-L580)

**验证进度（2026-12-06）**　学习者已预测四种组合。此前 Windows Release 的 `--check-depth` 四项通过。本轮重跑时自检未收到模拟空格的释放事件，助手改用临时构建直接调用实验的按键处理函数切换状态，通过原有的 `glReadPixels` 读取中心像素。按表格顺序实测为蓝、红、红、红。本例的 D 键同时切换深度测试和写入。[实验源码](../../examples/cocos-batching/DepthLab.cpp) · [深度测试原理](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/01 Depth testing.md>)

### 延伸实验复盘

| 当时的问题 | 可以复查的对照 |
| --- | --- |
| 玻璃不写深度，后画的蓝块通过测试，最后会混成紫色吗？ | 黑底上先画半透明红玻璃，OpenGL 实测中心 RGB 为 (128, 0, 0)，深度仍是 1。后画不透明蓝块后变成 (0, 0, 255)，深度约 0.549。新片段自己的 Alpha 决定这次混合保留多少已有颜色。 |
| 如果海报和墙深度打平，每帧清空后按相同顺序画，为什么会闪？ | 24 位深度缓冲、先画海报后画墙。相机固定时，中心连续两帧都是墙。相机微移后变为海报，回到原位又变为墙。两个表面在同一刻度时，后画的墙通过 `≤`。落在相邻刻度时，更远的墙失败。 |
| 给共面海报加偏移，效果发生在哪里？ | 临时 Cocos 实验中只对海报开启 `GL_POLYGON_OFFSET_FILL` 并设置 `glPolygonOffset(0, -1)`。两者的 `positionZ` 相同，海报始终先画，偏移关、开、再关时，中心依次是蓝墙、红海报、蓝墙。 |

**先前的绘制还在 GPU 上运行，后一个回调改状态会影响它吗？** 本例队列依次收到 `before`、海报的三角形命令、`after`。Renderer 遇到自定义命令先 `flush()` 再执行回调，因此海报的 `glDrawElements()` 排在打开和关闭偏移之间。GPU 可以重叠执行不同绘制的工作，但海报始终使用这次绘制对应的状态。具体硬件怎样保存状态或调度相关阶段，无法从 Cocos 源码判断。[自定义命令的执行](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCRenderer.cpp#L445-L451) · [提交三角形批次](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/renderer/CCRenderer.cpp#L845-L851)

## 04 三角形的窗口坐标与像素覆盖

按 800 × 600 像素的视口推演，窗口坐标原点在左下。顶点着色器输出的 `w = 1`，三个顶点的归一化设备坐标（NDC）分别是 A(−0.5, −0.5)、B(+0.5, −0.5)、C(0, +0.5)。横纵坐标的 −1 和 +1 对应视口的两条边。

**学习者判断（2026-12-06）**　(400, 300) 在橙色三角形内，(100, 75) 在青灰色背景上。采用反算 NDC 的方法，用第二个点的 x 小于三角形最左端排除覆盖，两处颜色判断均正确。

**换算复核**　窗口位置先除以视口尺寸得到 0 到 1 的比例，再乘 2 减 1。按几何位置计算，(400, 300) 对应 (0, 0)，位于三角形的对称轴上，介于底边和顶点之间。(100, 75) 对应 (−0.75, −0.75)，其 x 小于 A 的 −0.5。原先给中心算出的 (−0.5, −0.5) 恰好是 A 的 NDC。

**学习者反算**　A 的窗口坐标是 (200, 150)，与视口映射相符。NDC 的 −0.5 对应从左边或下边起四分之一的位置。示例按实际帧缓冲的宽高取中心和左下八分之一处，适用于不同显示缩放。

**斜边覆盖复核**　学习者正确算出 AC 中点 (300, 300)，也正确比较出 250 < 300，但把左斜边朝向内部的一侧判反了。沿 y = 300 从左往右走，在 x = 300 处进入三角形，在 x = 500 处离开。因此 (250, 300) 位于青灰色背景上。

**收尾**　学习者已理解二维叉积的分量公式，希望后续以实际渲染问题为主。像素覆盖的手算到此结束。[拖动箭头复习叉积](interactive/cross-product.html)

**准备情况（2026-12-06）**　助手已增量构建 Windows x64 Release，并运行 `hello_triangle.exe --check`，两处像素自检通过。[顶点、着色器与像素检查](../../examples/learnopengl/hello_triangle.cpp)

## 05 镜像与背面剔除

**问题**　同一个模型开启背面剔除后，为什么沿 X 轴做镜像会让原先看得到的面消失？示例以逆时针为正面，M 把 X 缩放在 +1 和 −1 之间切换，C 切换背面剔除。窗口标题显示两个开关的当前状态。[三角形实验源码](../../examples/learnopengl/hello_triangle.cpp)

**对照**　从两个开关都关闭开始。先按 C 开启背面剔除，再按 M 做水平镜像，最后保持镜像再按 C 关闭剔除。学习者已确认理解镜像、绕序与剔除，最后澄清的是管线位置：按窗口坐标判断整个三角形的朝向，在为它生成片段前完成剔除。

**验证（2026-12-06）**　助手在 Windows x64 Release 运行 `hello_triangle.exe --check`。镜像与背面剔除同时开启时，中心像素为背景色；其余三种组合的中心为橙色。四种组合的背景取样均通过。

## 06 灯光颜色与着色器输入

**学习者解释**　小方块一直是白色，因为它的片段着色器固定输出白色。要让它显示当前光色，可以让它的片段着色器直接输出收到的颜色。

**数据来源**　按住 G 时 CPU 选择绿色，松开时选择白色；CPU 在绘制大方块前把 `lightColor` 写入 `object.program`。随后才切换到 `lamp.program` 绘制小方块。若要同步灯的外观，需给灯的程序声明并设置自己的 `lightColor` uniform，再由片段着色器输出它。[着色器与绘制调用](../../examples/learnopengl/lighting_colors.cpp)

**自测**　如果只跳过 `drawCube(lamp, view, projection)`，按住 G 时大方块会是什么颜色？

**助手验证（2026-12-06）**　Windows x64 Release 的 `lighting_colors.exe --check` 通过。物体中心在白光和绿光下分别通过 RGB (255, 128, 79) 和 (0, 128, 0) 的取样检查，小方块两次都通过白色检查。各通道容差为 2。

## 07 移动点光源与漫反射

**操作**　在页首的 `lighting_colors` 窗口中按 → 进入漫反射视角，再按 ← 把灯从右前方移到左前方。两次使用同一相机，只改变光源的 X 坐标。小白块跟随光源的位置。按 0 回到上一节的纯颜色实验。

**学习者的问题**　屏幕像素怎样获得模型表面的法线，进入 NDC 后还能在哪里算光照？本例给立方体每个面的六个顶点条目写入同一条朝外法线。顶点着色器分别输出裁剪位置、世界位置和世界法线；片段着色器使用插值后的后两项来计算直接漫反射。左右切灯时右侧面的法线始终朝 +X。[顶点属性与着色器](../../examples/learnopengl/lighting_colors.cpp)

**助手验证（2026-12-06）**　Windows x64 Release 像素自检通过。同一右侧面取样在右灯时读到 RGB (110, 55, 34)，左灯时通过黑色检查（各通道容差 2）。原有白光和绿光检查也通过。本例只算直接漫反射，关闭环境光、高光及距离衰减。

**学习者判断**　大方块静止，右侧面法线 N 不变；光源移动改变的是片段指向灯的 L。对右侧面 N = (1, 0, 0)，点乘就是 L 的 X 分量。

**视角疑问**　右灯看起来像在后方。按 → 时灯在 (1.5, 1.2, 1.5)，相机在 (2.6, 1.7, 4.2)，方块中心在原点。沿相机视线量深度，灯中心约为 2.89，方块中心约为 5.22。灯在方块朝向相机的一侧；小白块本身尺寸更小，屏幕上的大小不能单独用来推断远近。

## 08 移动相机与镜面高光

**待观察**　在 `lighting_colors` 窗口用数字 1、2 切换相机。两个相机都瞄准方块正面中心 (0, 0, 0.5)，观察屏幕中心就能比较同一处表面。先切换一次，再按住 S 打开 Phong 镜面高光，保持 S 按下时重复切换。光源位置、材质和方块固定。

**待解释**　同一个表面点的 N 和 L 都保持不变，为什么打开高光后换相机仍能改变该点的亮度？[片段着色器](../../examples/learnopengl/lighting_colors.cpp)

**助手验证（2026-12-06）**　Windows x64 Release 四种组合的中心像素检查通过。纯漫反射两机位的期望 RGB 均为 (237, 118, 73)，叠加高光后机位 1 的期望 RGB 为 (255, 255, 239)，机位 2 仍为 (237, 118, 73)；各通道容差为 2。

### 迁移到 Cocos2d-x 3.17.2 的普通 Sprite

学习者关心同一盏灯如何只影响选定的精灵。可以给这些普通 Sprite 设置同一个 `GLProgramState`，用 `setUniformVec3` 更新世界空间光源位置。`Sprite::draw` 把节点当前的 state 放进原有 `TrianglesCommand`，执行批次时才应用 uniform。不同光照组若需要同时使用不同的值，可共用 program、各自持有 state。材质 ID 包含 state 指针、纹理与混合因子，共享 state 的兼容相邻命令仍有机会合批。[Sprite 提交](../../engine/cocos2d-x/cocos/2d/CCSprite.cpp) · [材质与 state](../../engine/cocos2d-x/cocos/renderer/CCTrianglesCommand.cpp)

沿用普通 2D 三角形批次时，Renderer 在 CPU 端把位置转到世界空间，自定义顶点着色器可以把 `a_position.xyz` 传给片段着色器，并沿用默认的 `CC_PMatrix * a_position` 计算裁剪位置。标准顶点包含位置、颜色和 UV；未绕 X/Y 轴倾斜的 XY 平面精灵可采用固定世界法线 +Z。[批次顶点变换](../../engine/cocos2d-x/cocos/renderer/CCRenderer.cpp) · [Sprite 默认顶点着色器](../../engine/cocos2d-x/cocos/renderer/ccShader_PositionTextureColor_noMVP.vert)

## 09 让一组 Sprite 受光

上下两排各有三个相同的普通 Sprite，共用纹理和顶点颜色。上排共享一份自定义 GLProgramState，下排保留默认着色器。空格松开时灯在上排左、右两个精灵的正上方之间切换，Z 始终为 90。每次只更新一次世界空间的 `u_lightPos`。[实验代码](../../examples/cocos-batching/SpriteLightLab.cpp)

**学习者判断**　灯在左边时，上排左侧片段指向灯的方向与法线夹角小，所以更亮；灯移到右边，两端明暗互换。共享的是灯的世界位置，各片段计算 L 时减去的是各自的位置。上排中央点到两个对称灯位的 L 横向分量相反，沿法线的分量相同，因此切灯前后其亮度相同。下排保持默认着色器，不使用这个光源 uniform。

**分组光照**　学习者判断两排可以共用着色器程序，独立保存灯位。具体是用同一个 `program` 调用两次 `GLProgramState::create(program)`。每份 state 给同名 `u_lightPos` 保存自己的值，渲染对应批次时应用。F 在默认下排和固定右灯之间切换，空格只更新上排 state。

**验证（2026-12-06）**　助手在 Windows Release 下通过窗口按键路径切换光源，两种灯位下六个方块的中心颜色均通过检查。上排按平面法线和各自的世界位置计算，下排按原始颜色核对，RGB 各通道容差为 3。

扩展自检也已通过：在上排灯的左右两种位置分别检查下排默认颜色和固定右灯的渐变，并检查 F 切回默认后的六个中心像素。

**复习两个类的定位**　`GLProgram` 包装链接好的 OpenGL 程序。GLSL 声明 `uniform vec3 u_lightPos`，两份 state 都可以给这个输入提供值。`GLProgramState` 持有 program 并保存准备应用的参数；调用 `setUniformVec3` 修改该 state，批次绘制前的 `apply` 才使用程序并应用参数。灯移动时只更新对应的 state。`create(program)` 每次创建独立状态，`getOrCreateWithGLProgram(program)` 对同一 program 返回缓存的共享状态。[状态创建与应用](../../engine/cocos2d-x/cocos/renderer/CCGLProgramState.cpp) · [共享缓存](../../engine/cocos2d-x/cocos/renderer/CCGLProgramStateCache.cpp)

## 10 相同参数的 state 与合批

在 `sprite-light` 窗口按 B，从普通光照依次进入共享、交替、分组三种对照，再回到普通光照。对照期间固定灯位。交替模式为下排复制一份 state；进入分组模式时保留这两份 state，只调整下排的 localZOrder，让上排先提交。

**助手实测**　Windows Release 的共享模式为 1 批，交替模式为 6 批，分组模式为 2 批。三帧完整 RGBA 读回逐字节相同。引擎的材质标识包含 state 指针，相邻命令的标识相同才有机会合批。[材质标识](../../engine/cocos2d-x/cocos/renderer/CCTrianglesCommand.cpp) · [场景对照](../../examples/cocos-batching/SpriteLightLab.cpp)

**学习者判断**　“两个”，因为材质 ID 相同的命令排到了一起。在这组互不遮挡的精灵里，A A A 形成第一批，B B B 形成第二批。

## 11 半透明精灵的顺序与逐精灵光照

六个 Sprite 共用白色纹理与直通 Alpha 混合，透明度为 144/255。相邻精灵重叠，暖光组 A、冷光组 B 交替提交。按 1 至 4 切换模式，比较中央叠色区域与标题栏的批次。目标是整帧与模式 1 相同，并把六次绘制合成一次。

| 按键 | 提交方式 | 批次 | 中心 RGB（Windows Release 实测） |
| --- | --- | ---: | --- |
| 1 | 按原顺序提交，组号存于各组 state | 6 | (149, 87, 76) |
| 2 | 按材质分组，改变半透明绘制顺序 | 2 | (48, 108, 177) |
| 3 | 保持原顺序，两盏灯共享一份 state，每个 Sprite 携带组号 | 1 | (149, 87, 76) |
| 4 | 保持原顺序，冷光组的两个三角形各反转绕序，用 gl_FrontFacing 选灯 | 1 | (149, 87, 76) |

**学习者方案**　把两组分别编码为正、背面。光栅化时 GPU 根据窗口空间绕序判定图元朝向，片段着色器可直接读取它。Windows 下模式 4 与基准整帧逐字节一致。背面剔除须关闭；若模型或父节点的镜像翻转了屏幕绕序，还需补偿才能保持原灯组。

**实现与验证**　模式 3 在每个精灵的四个顶点上写入相同的组号，实验把顶点色 R 通道留作组号，A 通道继续保存透明度。片段着色时用组号选灯。若已有材质用 R 做染色，需要另选能够携带组号的数据位置。Windows 的 `--check-transparent-light` 比较完整 RGBA 缓冲，模式 2 与基准不同，模式 3 与基准逐字节相同。[实验代码](../../examples/cocos-batching/TransparentLightLab.cpp)

## 12 模型加载与骨骼挂点

**从加载到播放**　学习者已读完模型加载，接下来的问题是“现在模型是静态的，怎样让它动起来”。在兽人的文本资源 `orc.c3t` 中，网格顶点含骨骼索引和权重，`Take 001` 动画片段长 3.033 秒，有 32 条骨骼轨道，其中一条叫 `Bip001 R Hand`。运行实验加载二进制资源 `orc.c3b`；`Sprite3D::create` 创建可绘制角色，`Animation3D::create` 取得动画数据，`actor->runAction(RepeatForever::create(Animate3D::create(_animation)))` 推进播放时间。按空格暂停，角色会停在当前姿势并继续显示。[兽人文本资源](../../engine/cocos2d-x/tests/cpp-tests/Resources/Sprite3DTest/orc.c3t) · [播放入口](../../examples/cocos-batching/ModelAttachmentLab.cpp)

**问题**　两个兽人使用同一角色模型、挥斧动画和独立斧头模型。左侧将右手初始变换复制给角色根节点下的武器挂点；右侧让挂点成为右手骨骼挂接节点的子节点。两把斧头起初都对齐，随后一把与手分离。按空格同时暂停或恢复两个角色。观察角色根节点、动画骨骼和独立武器分别从哪里取得变换。

**只同步位置会怎样？**　这是在窗口里的左右对照之外再想一步。假设程序能让握点每帧都对齐，手腕原地转动时，斧刃仍然可能朝错方向。看图中间和右边：黑点都在手上，斧头相对手的角度却只有右边保持一致。

![握点相同，斧头只跟随位置和跟随手腕姿态的区别](../LearnOpenGL-CN/docs/img/08/01/wrist-attachment.png)

**从这里读**　先看斧头导读，再看原文的骨架层次图和关键帧动图，顺着肩、前臂、手腕理解父子变换。武器跟随手腕只需要一个挂点；想理解弯肘时皮肤怎样变形，再读多骨骼权重。[骨骼动画导读与原文](<../LearnOpenGL-CN/docs/08 Guest Articles/2020/01 Skeletal Animation.md>)

**待判断**　如果只拿到角色的世界变换和武器的握持偏移，还缺哪一层随动画变化的数据？握持偏移应在哪个坐标系保存，才能跟随手腕旋转？

**验证**　Windows Release 运行 `--check-model-attachment`。起始两侧的握点与各自右手均在 0.01 个世界单位内。动画中一次采样，左侧距离为 11.13，右侧为 0.00。阈值检查取首次超过 10 的帧，具体距离随采样时机变化。[对照场景](../../examples/cocos-batching/ModelAttachmentLab.cpp) · [官方示例](../../engine/cocos2d-x/tests/cpp-tests/Classes/Sprite3DTest/Sprite3DTest.cpp) · [Cocos 骨骼挂点](../../engine/cocos2d-x/cocos/3d/CCAttachNode.cpp)

### 从骨骼姿势到兽人身上的一个顶点

本地浏览器打开[袖子蒙皮交互图](interactive/sleeve-skinning.html)，将角度从 0° 拖到 90°。肘部顶点的两个候选位置随骨骼分开，权重各半的顶点始终落在两者中点。

学习者已能口述关键帧插值、骨骼树和顶点蒙皮，并提出逐顶点计算也可以移到 CPU。两种实现都可以；差别在于每帧传给 GPU 的是变形后的顶点，还是供多个顶点复用的骨骼矩阵。教程的顶点着色器直接使用当前姿势的矩阵，无需自行推进动画时间。

在 `orc.c3t` 的 `shape1_part1` 中，按 0 起算的顶点 83 受左上臂（索引 1）和左前臂（索引 9）各 0.5 的影响。加载时绑定的顶点位置、索引与权重可以复用。每帧沿骨骼树组合姿势，再把当前骨骼的累计变换乘以逆绑定矩阵，形成蒙皮矩阵表 M。该点当帧的位置是 `0.5 * (M[1] * p) + 0.5 * (M[9] * p)`。父骨骼的运动已经包含在子骨骼的累计变换里。[兽人资源](../../engine/cocos2d-x/tests/cpp-tests/Resources/Sprite3DTest/orc.c3t) · [蒙皮矩阵表](../../engine/cocos2d-x/cocos/3d/CCMeshSkin.cpp) · [顶点蒙皮](../../engine/cocos2d-x/cocos/renderer/ccShader_3D_PositionTex.vert)

### 跑步时挥斧：肩骨这一帧听谁的？

同一个角色网格可以复用同一套蒙皮绑定来播放跑步或攻击。顶点只存骨骼索引和蒙皮权重。动画片段另存每根骨骼的局部姿势随时间变化的轨道。

一种上半身覆盖方案是让跑步时间持续推进；攻击层只覆盖选中的脊柱、肩和手臂，腿和根节点仍取跑步姿势。攻击影响范围由骨骼遮罩指定，淡入淡出控制交接速度，优先级用于裁决同一区域的动作冲突。先得到每根骨骼唯一的当帧局部姿势，再沿树累计并蒙皮；袖子顶点原有的上臂、前臂权重保持不变。

**源码范围**　Cocos2d-x 3.17.2 的 `Animate3D::setWeight` 设置整段动作的混合权重，`Bone3D` 合并各动作提交给同一根骨骼的姿势。上半身遮罩是本节的需求设计，当前兽人实验只播放一段动画。[动作权重](../../engine/cocos2d-x/cocos/3d/CCAnimate3D.h) · [骨骼姿势合并](../../engine/cocos2d-x/cocos/3d/CCSkeleton3D.cpp)

**学习者复盘（2026-12-06）**　“跑步和攻击”可以各自采样关键帧，再按骨骼混合两份局部姿势。动作交接时，运行时沿淡入淡出曲线求当前混合比例。袖子的权重通常在绑定阶段先生成初值，制作者摆姿势看变形，再用软笔刷成片调整和平滑。导出后，每个顶点携带自己的骨骼索引与权重，切换动作时继续使用。

### 从 Cocos 的 Spine 播放接口理解一帧

学习者在 Cocos 里调用过 Spine 播放接口，还没接触过它的运行时实现。以项目自带的 `spineboy-ess.json` 为例，`front-upper-arm` 骨骼的父级是 `torso`，对应插槽挂着上臂图片。动画 `walk` 给这根骨骼写了旋转关键帧。播放时先推进时间、采样动画到骨架，再沿层级计算变换。绘制普通图片附件时，运行时用插槽对应骨骼的变换计算图片四角的位置，沿用图集 UV 提交三角形。这个例子只需理解一张图片跟一根骨骼；带权重的网格附件另走逐顶点计算路径。[Spine 示例数据](../../engine/cocos2d-x/tests/cpp-tests/Resources/spine/spineboy-ess.json) · [每帧更新](../../engine/cocos2d-x/cocos/editor-support/spine/SkeletonAnimation.cpp) · [附件绘制](../../engine/cocos2d-x/cocos/editor-support/spine/SkeletonRenderer.cpp)

## 学习范围与其他入口

已有四年 Cocos 使用经验，已初读 LearnOpenGL 前四大章，能读懂示例中的 API 调用。阶段目标是能从现象提出具体的渲染机制，找到引擎实现，再用一组对照判断优化收益。实验和源码以 Cocos2d-x 3.17.2 为准。[教程目录](../LearnOpenGL-CN/mkdocs.yml)

<details>
<summary>查看构建、自检和其他实验命令</summary>

新检出可以运行 `setup` 准备全部程序。单个实验在启动前会增量构建对应程序。重新运行构建命令前，先关闭正在运行的实验窗口。

```console
cmake -P scripts/rendering-lab.cmake -- setup
cmake -P scripts/rendering-lab.cmake -- build
cmake -P scripts/rendering-lab.cmake -- cpp-tests
cmake -P scripts/rendering-lab.cmake -- hello_window
cmake -P scripts/rendering-lab.cmake -- hello_triangle
cmake -P scripts/rendering-lab.cmake -- lighting_colors
cmake -P scripts/rendering-lab.cmake -- check
```

`check` 在图形会话里运行三个 OpenGL 示例，以及合批、透明混合和深度测试的自检。[统一入口](../../scripts/rendering-lab.cmake)

</details>

## 前四章覆盖表

助手在相关练习完成后更新这里的状态。`能解释` 表示可以预测一个现象，`能定位` 表示找得到相关 Cocos 调用、源码或绘制事件，`已验证` 表示已有可复现的实验。以下问题可以用 Cocos 场景或教程示例回答。

### 01 入门

| 小节 | 检查问题 | 状态 |
| --- | --- | --- |
| [OpenGL](<../LearnOpenGL-CN/docs/01 Getting started/01 OpenGL.md>) | 从 `Sprite::draw()` 到实际 draw，哪些工作发生在 CPU？ | 能解释 |
| [创建窗口](<../LearnOpenGL-CN/docs/01 Getting started/02 Creating a window.md>) | 谁创建图形上下文？它和窗口、渲染线程有什么关系？ | 初读 |
| [你好，窗口](<../LearnOpenGL-CN/docs/01 Getting started/03 Hello Window.md>) | 清屏、提交绘制、交换缓冲分别在哪一步？ | 初读 |
| [你好，三角形](<../LearnOpenGL-CN/docs/01 Getting started/04 Hello Triangle.md>) | 四个 Sprite 顶点怎样经索引变成两个三角形？Cocos 在哪里发出索引绘制？ | 已口述，已核对源码 |
| [着色器](<../LearnOpenGL-CN/docs/01 Getting started/05 Shaders.md>) | 顶点属性、uniform、顶点到片元的插值各自传什么？ | 初读 |
| [纹理](<../LearnOpenGL-CN/docs/01 Getting started/06 Textures.md>) | 图集里的 Sprite 如何用 UV 选出子区域？放大和缩小分别怎样采样？ | 初读 |
| [变换](<../LearnOpenGL-CN/docs/01 Getting started/07 Transformations.md>) | 调换旋转和平移的先后，Sprite 轨迹会怎么变？ | 初读 |
| [坐标系统](<../LearnOpenGL-CN/docs/01 Getting started/08 Coordinate Systems.md>) | 局部坐标怎样经过父节点、相机和投影最终到屏幕？ | 已推导透视除法与视口映射，待实验 |
| [摄像机](<../LearnOpenGL-CN/docs/01 Getting started/09 Camera.md>) | 相机移动为什么等效于场景反方向移动？正交与透视会怎样影响大小？ | 初读 |
| [复习](<../LearnOpenGL-CN/docs/01 Getting started/10 Review.md>) | 选一张精灵，口述数据从节点到屏幕的路径。 | 已口述并校正阶段顺序 |

### 02 光照

| 小节 | 检查问题 | 状态 |
| --- | --- | --- |
| [颜色](<../LearnOpenGL-CN/docs/02 Lighting/01 Colors.md>) | 固定材质色，只把白灯换成绿灯，物体颜色怎样变？ | 初读 |
| [基础光照](<../LearnOpenGL-CN/docs/02 Lighting/02 Basic Lighting.md>) | 移动光源或相机分别影响哪些光照项？非均匀缩放会怎样影响法线？ | 初读 |
| [材质](<../LearnOpenGL-CN/docs/02 Lighting/03 Materials.md>) | 高光大小和强度分别受什么参数控制？ | 初读 |
| [光照贴图](<../LearnOpenGL-CN/docs/02 Lighting/04 Lighting maps.md>) | 同一模型如何让不同区域反射不同的颜色或高光？ | 初读 |
| [投光物](<../LearnOpenGL-CN/docs/02 Lighting/05 Light casters.md>) | 在 Cocos 的平行光、点光源和聚光灯里，哪些量会随位置变化？ | 初读 |
| [多光源](<../LearnOpenGL-CN/docs/02 Lighting/06 Multiple lights.md>) | 增加灯光数量后，当前 Mesh 走的着色器或 uniform 更新会如何变？ | 初读 |
| [复习](<../LearnOpenGL-CN/docs/02 Lighting/07 Review.md>) | 对同一模型切换一种灯光或材质，先预测再观察高光变化。 | 初读 |

### 03 模型加载

| 小节 | 检查问题 | 状态 |
| --- | --- | --- |
| [Assimp](<../LearnOpenGL-CN/docs/03 Model Loading/01 Assimp.md>) | 教程怎样把资产转换成节点、网格和材质？当前 Cocos 的 `Bundle3D` 怎样做类似的事？ | 初读 |
| [网格](<../LearnOpenGL-CN/docs/03 Model Loading/02 Mesh.md>) | 顶点属性、索引与材质怎样进入一次网格绘制？ | 初读 |
| [模型](<../LearnOpenGL-CN/docs/03 Model Loading/03 Model.md>) | 两个外观相近的模型，网格或材质拆分不同会怎样改变实际绘制？ | 初读 |

### 04 高级 OpenGL

| 小节 | 检查问题 | 状态 |
| --- | --- | --- |
| [深度测试](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/01 Depth testing.md>) | 3D 物体交换提交顺序时，什么情况下遮挡会变化？如何区分深度测试和深度写入？ | 本阶段已完成，四种组合已预测、验证并复盘 |
| [模板测试](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/02 Stencil testing.md>) | `ClippingNode` 怎样标记允许绘制的区域？嵌套裁剪会增加哪些操作？ | 初读 |
| [混合](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/03 Blending.md>) | 两张半透明 Sprite 如何受绘制顺序和预乘 Alpha 影响？ | 能解释 |
| [面剔除](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/04 Face culling.md>) | 镜像缩放后模型有一面消失，如何检验是否是顶点绕序？ | 已理解绕序与剔除时机，四种状态已自检 |
| [帧缓冲](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/05 Framebuffers.md>) | `RenderTexture` 的绘制何时切换 FBO？降低离屏分辨率会改变什么？ | 初读 |
| [立方体贴图](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/06 Cubemaps.md>) | 天空盒为什么用方向采样？相机平移和旋转各有什么影响？ | 初读 |
| [高级数据](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/07 Advanced Data.md>) | 静态与逐帧更新的缓冲，用什么证据能定位上传成本？ | 初读 |
| [高级 GLSL](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/08 Advanced GLSL.md>) | 哪些数据可以跨着色器共享？怎样从源码或捕获辨认实际绑定？ | 初读 |
| [几何着色器](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/09 Geometry Shader.md>) | 它接收什么、生成什么？当前运行环境是否支持它？ | 初读 |
| [实例化](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/10 Instancing.md>) | 同网格多实例怎样共用顶点数据？一次实例化绘制与 Sprite 合批的数据布局有什么差别？ | 初读 |
| [抗锯齿](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/11 Anti Aliasing.md>) | MSAA 影响哪些边缘？如何检查当前渲染目标的实际采样数？ | 初读 |
