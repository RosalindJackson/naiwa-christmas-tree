# 🎄 奶蛙粒子圣诞树

一棵由粒子组成的 3D 圣诞树：螺旋光带、闪烁彩灯、树顶星星、飘雪，树上挂着 19 只摇晃的奶蛙，并带背景音乐。

提供两个版本：

| 版本 | 位置 | 说明 |
|---|---|---|
| 网页版 | `index.html` | 单文件，图片和音乐已内嵌，浏览器直接打开，手机电脑都能看 |
| C++ 桌面版 | `src/test.cpp` | Visual Studio 2022 + SFML，Windows 运行 |

在线体验：`https://<你的用户名>.github.io/<仓库名>/`（启用 GitHub Pages 后可用）

## 操作方式

- 拖动：旋转（松手后慢速自动旋转）
- 滚轮 / 双指：缩放
- 键盘 ← →：微调旋转角度
- 网页版因浏览器限制，音乐可能需要先轻触一下屏幕才会响

## 网页版：直接用

双击 `index.html` 即可，不需要安装任何东西。
想自己发布成链接：在仓库 Settings → Pages 中选择 `main` 分支、`/(root)` 目录。

## C++ 桌面版：自己编译

环境：Windows、Visual Studio 2022（安装“使用 C++ 的桌面开发”）、SFML 3.x（代码按 SFML 3.1 的写法编写，需要 C++17）。

1. 到 <https://www.sfml-dev.org/download/> 下载与 VS2022 对应的 SFML，解压到任意位置，例如 `C:\SFML`。
2. 在 VS 新建“控制台应用”项目，把 `src/test.cpp` 添加进去（替换默认的 main 文件）。
3. 项目属性（配置选“所有配置”，平台选 x64）：
   - C/C++ → 语言 → C++ 语言标准：`ISO C++17` 或更高
   - C/C++ → 常规 → 附加包含目录：`C:\SFML\include`
   - 链接器 → 常规 → 附加库目录：`C:\SFML\lib`
   - 链接器 → 输入 → 附加依赖项：
     - Release：`sfml-graphics.lib;sfml-window.lib;sfml-audio.lib;sfml-system.lib`
     - Debug：`sfml-graphics-d.lib;sfml-window-d.lib;sfml-audio-d.lib;sfml-system-d.lib`
4. 把 `C:\SFML\bin` 里的 dll 复制到生成的 exe 所在目录（Release 用不带 `-d` 的，Debug 用带 `-d` 的）。
5. 把 `assets/` 里的 `f01.png` 和 `background.mp3` 复制到 exe 所在目录（程序按相对路径读取）。
   用 VS 直接运行（F5）时，也可以把它们放到项目目录，或在项目属性 → 调试 → 工作目录里指向 `assets` 文件夹。
6. 选择 x64 + Release，生成并运行。

常见问题：
- 弹窗提示缺少 `sfml-xxx.dll`：第 4 步的 dll 没复制对。
- 提示无法加载 `f01.png` 或 `background.mp3`：第 5 步的素材没放对位置。
- 链接错误：确认平台是 x64，且库的版本与 Debug / Release 对应。

## 目录结构

```
index.html        网页版（单文件）
src/test.cpp      C++ 源码
assets/           图片和背景音乐
```

## 许可与素材

代码以 MIT 协议发布，见 `LICENSE`。
`assets/` 中的图片和音乐的版权归其原作者所有，不属于 MIT 许可范围。
