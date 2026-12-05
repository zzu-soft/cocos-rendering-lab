# Cocos 渲染学习笔记

## 继续学习

**当前进度（2026-12-06）**　已能从 Android 启动和 Lua 创建场景，口述到一个 Sprite 怎样成为屏幕上的像素。深度测试实验已收尾，接下来用两个像素检查对视口映射的理解。[从启动到呈现的阶段复盘](#从启动到呈现的阶段复盘)

**已完成**　[合批耗时判断](#合批耗时判断)、[半透明 Sprite 的绘制顺序](#02-半透明-sprite-的绘制顺序)、[预乘 Alpha 与混合因子的配对](#预乘-alpha-对照)、[深度测试与绘制顺序](#03-深度测试与绘制顺序)。

**下一步**　[04 三角形的窗口坐标与像素覆盖](#04-三角形的窗口坐标与像素覆盖)。先把三个顶点放到视口里，预测两个采样点的颜色，再打开窗口对照。

macOS 和 Windows 都在仓库根目录运行这条命令打开三角形实验。[工具链安装](../../README.md#快速开始)

```console
cmake -P scripts/rendering-lab.cmake -- hello_triangle
```

复习两个重叠方块实验时，把命令末尾的 `hello_triangle` 换成下表对应的入口。空格交换节点的 `localZOrder`，也就是本例的提交顺序。方块的颜色和空间坐标 `positionZ` 固定。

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

**待预测**　按 800 × 600 像素的视口推演，窗口坐标原点在左下。顶点着色器输出的 `w = 1`，三个顶点的归一化设备坐标（NDC）分别是 A(−0.5, −0.5)、B(+0.5, −0.5)、C(0, +0.5)。横纵坐标的 −1 和 +1 对应视口的两条边。

先定位三个顶点，判断 (400, 300) 和 (100, 75) 各自落在橙色三角形还是青灰色背景上，再运行页首命令对照。完成标准是能用顶点的窗口位置解释两处取样结果。示例按实际帧缓冲的宽高取中心和左下八分之一处，适用于不同显示缩放。

**准备情况（2026-12-06）**　助手已增量构建 Windows x64 Release，并运行 `hello_triangle.exe --check`，两处像素自检通过。学习者的预测与观察留待本节记录。[顶点、着色器与像素检查](../../examples/learnopengl/hello_triangle.cpp)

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
| [面剔除](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/04 Face culling.md>) | 镜像缩放后模型有一面消失，如何检验是否是顶点绕序？ | 初读 |
| [帧缓冲](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/05 Framebuffers.md>) | `RenderTexture` 的绘制何时切换 FBO？降低离屏分辨率会改变什么？ | 初读 |
| [立方体贴图](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/06 Cubemaps.md>) | 天空盒为什么用方向采样？相机平移和旋转各有什么影响？ | 初读 |
| [高级数据](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/07 Advanced Data.md>) | 静态与逐帧更新的缓冲，用什么证据能定位上传成本？ | 初读 |
| [高级 GLSL](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/08 Advanced GLSL.md>) | 哪些数据可以跨着色器共享？怎样从源码或捕获辨认实际绑定？ | 初读 |
| [几何着色器](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/09 Geometry Shader.md>) | 它接收什么、生成什么？当前运行环境是否支持它？ | 初读 |
| [实例化](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/10 Instancing.md>) | 同网格多实例怎样共用顶点数据？一次实例化绘制与 Sprite 合批的数据布局有什么差别？ | 初读 |
| [抗锯齿](<../LearnOpenGL-CN/docs/04 Advanced OpenGL/11 Anti Aliasing.md>) | MSAA 影响哪些边缘？如何检查当前渲染目标的实际采样数？ | 初读 |
