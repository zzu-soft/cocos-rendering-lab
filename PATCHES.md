# 兼容性补丁记录

Cocos2d-x 3.17.2 发布于 2019 年，直接在现代 macOS（15.x）+ Xcode 16 上构建会遇到若干问题。
下面每一处都是**真实踩到的坑**，恰好对应前面聊过的"平台差异"和"渲染流程"知识点。

可应用的补丁位于 `patches/cocos2d-x-3.17.2-macos.patch`，基于上游 Cocos2d-x `3.17.2`。原始文件可在该版本的 Git 历史中查看。

---

## 1. `iconv` 类型不匹配 —— macOS 15 SDK

**文件**：`cocos/2d/CCFontAtlas.cpp`（第 133、243 行）

**现象**：
```
error: no matching function for call to 'iconv_close'
error: no matching function for call to 'iconv'
```

**根因**：引擎头文件把编码转换句柄声明成 `void* _iconv`，而现代 SDK 里 `iconv_t`
是 `struct __tag_iconv_t *`。旧 SDK 里 `iconv_t` 恰好就是 `void*`，所以能隐式转换；
现在不行了。这是典型的 **ABI / 类型定义随 SDK 演进变化**。

**改法**：调用处加显式转换
```cpp
iconv_close((iconv_t)_iconv);
iconv((iconv_t)_iconv, (char**)&pin, &inLen, &pout, &outLen);
```

---

## 2. `std::function` 未包含头文件 —— 编译器变严格

**文件**：`cocos/audio/apple/AudioCache.h`

**现象**：
```
error: no template named 'function' in namespace 'std'
```

**根因**：代码用了 `std::function` 却没 `#include <functional>`，靠其他头文件"顺带"
引入。新版 libc++ 不再间接暴露该头文件。

**改法**：显式 `#include <functional>`。

---

## 3. `AudioSession` 枚举重复定义 —— 平台 API 收敛

**文件**：`cocos/audio/mac/CDXMacOSXSupport.h`

**现象**：
```
error: redefinition of enumerator 'kAudioSessionProperty_OtherAudioIsPlaying'
```

**根因**：引擎为老版 macOS 自己定义了一份枚举，但现代 SDK 的 `AudioToolbox`
已经提供同名常量。

**改法**：删掉本地枚举声明，直接用系统提供的。

---

## 4. `AudioSessionGetProperty` 在 macOS 上不可用

**文件**：`cocos/audio/mac/CDAudioManager.m`（第 329、486 行附近）

**现象**：
```
error: 'AudioSessionGetProperty' is unavailable: not available on macOS
```

**根因**：这是 iOS 的音频会话 API，旧 SDK 在 macOS 上给了个空壳实现，新 SDK
直接标记为不可用。

**改法**：按语义降级——"是否在播放其他音频"恒返回 NO；"当前音频路由"置 NULL
（后续代码已有 NULL 分支）。

> 学习环境不做音频，所以这些降级不影响渲染学习。音频测试项会静音，属预期。

---

## 5. `Info.plist` 里的变量没被替换 → 应用名和可执行文件名为空

**文件**：`tests/cpp-tests/proj.mac/Info.plist`、`tests/cpp-empty-test/proj.mac/Info.plist`

**现象**：构建出的 bundle 中
```
CFBundleExecutable = ""
CFBundleName       = ""
CFBundleIdentifier = "$(PRODUCT_BUNDLE_IDENTIFIER)"
```

**根因**：这个 plist 原本是 Xcode 工程模板，用的是 Xcode 变量
`${EXECUTABLE_NAME}` / `${PRODUCT_NAME}` / `$(PRODUCT_BUNDLE_IDENTIFIER)`。
CMake 只会替换自己认识的变量，其余原样保留或替换成空串。

**改法**：改成字面量（`cpp-tests`、`org.cocos2d.cpptests`、`10.15`）。

---

## 6. `MainMenu.xib` 未编译成 nib → 窗口根本不显示 ⭐

**文件**：`tests/cpp-tests/CMakeLists.txt`、`tests/cpp-empty-test/CMakeLists.txt`

**现象**：进程能启动、日志正常、CPU 在渲染，但**屏幕上永远没有窗口**。
（`sample` 主线程可见 `Director::drawScene → NSOpenGLContext flushBuffer`，
说明渲染循环在跑，只是窗口没被显示。）

**根因**：CMake 的 `RESOURCE` 属性只是把 `MainMenu.xib` **原样拷贝**进
`Contents/Resources`。而 macOS 运行时加载的是**编译后的 `.nib`**
（`ibtool` 的产物），`.xib` 是源文件，运行时无法加载。
`Info.plist` 里 `NSMainNibFile = MainMenu` 指向的 nib 不存在 →
AppKit 找不到主 nib → 没有 delegate 接管 → 窗口从未 `orderFront`。

**改法**：构建后自动编译
```cmake
add_custom_command(TARGET ${APP_NAME} POST_BUILD
    COMMAND ibtool --compile
            "$<TARGET_BUNDLE_CONTENT_DIR:${APP_NAME}>/Resources/MainMenu.nib"
            "$<TARGET_BUNDLE_CONTENT_DIR:${APP_NAME}>/Resources/MainMenu.xib"
    VERBATIM)
```

> 这条最值得记住：**"进程活着 + 没报错 + 没窗口"** 不一定是渲染问题，
> 可能连窗口都没被创建/显示。判断顺序应该是"窗口存在吗 → 内容画了吗"。

---

## 7. 只构建 C++ 测试（缩短构建时间）

**文件**：`CMakeLists.txt`（根目录）

原配置 `BUILD_TESTS=ON` 会连带构建 js-tests / lua-tests / cpp-empty-test，
需要额外编译脚本引擎绑定，耗时翻倍。

**改法**：关闭 `BUILD_LUA_LIBS` / `BUILD_JS_LIBS`，只保留
`cpp-tests`（官方测试集）与 `cpp-empty-test`（空白画布）。

---

## 架构说明：为什么要 `x86_64`

第三方预编译库（`external/*/prebuilt/mac/*.a`，共 23 个）**全部只有 x86_64**
（部分还含 i386），没有 arm64。因此应用以 x86_64 构建，靠 **Rosetta 2** 转译运行
（本机已具备）。

如果将来想原生 arm64，需要自己从源码编译所有第三方库——那是另一个量级的工程。
