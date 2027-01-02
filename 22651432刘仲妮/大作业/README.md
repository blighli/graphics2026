# 十六小镇 · MBTI Town

《十六小镇》是一款面向 macOS 的三维生活模拟游戏。玩家可以从 16 种 MBTI 人格中选择角色，搭配发型和服装，搬进小镇。平日里，你可以打理屋后的农场、拜访邻居。到了每季的最后一天，居民们会在喷泉广场举办庆典。

![白天的小镇街景](docs/town.png)

| 小镇夜景 | 街角故事 |
| --- | --- |
| ![夜晚的小镇](docs/night.png) | ![街角的居民故事](docs/story.png) |

## 编译与运行

项目使用 **C++20**，依赖 macOS 系统框架，已在 Apple 芯片 Mac 上测试。安装 Xcode 命令行工具和 CMake 3.24 或更高版本后，在项目根目录执行以下命令。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 6
open build/Town16.app
```

[threepp 源码包](third_party/threepp-9a68803.tar.gz) 随项目提供，CMake 会自动解压。编译完成后，双击 `build/Town16.app` 即可离线游玩。游戏会自动保存进度，存档位于 `~/Library/Application Support/Town16Native/`。

## 第一次进镇

1. **创建角色**　选择「开始游戏」→「创建新存档」，选好人格和装扮后点击「搬入小镇」。按 `Esc` 可跳过开场短片。
2. **认识邻居**　点击地面让角色自动行走，或用 `WASD` 控制方向。走近居民后按 `E` 交谈。白天经过街角时，按 `Q` 可以看看附近发生的故事。
3. **打理农场**　按 `M` 打开地图，前往屋后的农场。用数字键 `1` 至 `4` 依次选择松土、播种、浇水和采收工具。作物按实际经过的时间生长，快进游戏时钟不会催熟作物。
4. **参加庆典**　按 `T` 打开「小镇时钟」，选择「去下个节日」→「去广场参加」。每季持续四个游戏日。春天翻牌配花，夏天按顺序点亮烟花，秋天按订单称重，冬天堆雪人。

按 `J` 可以查看小镇日记，按 `F` 钓鱼，按 `P` 拍照。按 `Esc` 可关闭面板或停止自动行走。

## 核心实现

[CMake](CMakeLists.txt) 将四个 C++ 模块编译为静态库 `TownEngine`。

| 模块 | 主要职责 |
| --- | --- |
| [World.cpp](src/World.cpp) | 地图寻路、碰撞检测、昼夜光照、作物生长与角色动作 |
| [Simulation.cpp](src/Simulation.cpp) | 居民日程、季节天气、好友关系、钓鱼与烹饪规则 |
| [Activities.cpp](src/Activities.cpp) | 农田产量计算、四季庆典的回合管理与胜负判定 |
| [Stage.cpp](src/Stage.cpp) | 使用 threepp 和 OpenGL 管理网格与纹理，完成物体拾取、阴影绘制和场景渲染 |

**角色如何绕开建筑？** `Navigation::path` 使用 A* 算法在网格上沿八个方向搜索路线。启用道路偏好时，靠近道路中心的格子通行代价更低，居民长距离出行时会倾向于沿街行走。找到路线后，程序会检查各段能否直达，在避开障碍物的前提下减少多余的转折。

**批量采收时，怎样避免采收顺序影响产量？** 如果相邻地块种了另一种作物并已浇水，当前地块就能多收一份。如果收完一块就立刻清空它，后采收的地块可能失去加成。`yields` 先根据采收前的整片农田计算各地块产量，再由[农场脚本](game/src/hobbies.js)统一结算。

### 窗口、界面与资源

- [Main.mm](src/Main.mm) 使用 Objective-C++、AppKit 和 WebKit 管理应用窗口与界面。[Film.mm](src/Film.mm) 使用 AVFoundation 播放开场短片。
- [JavaScript 脚本](game/src) 负责界面交互、场景编排、剧情和部分玩法逻辑，通过 [Bridge.mm](src/Bridge.mm) 调用 C++ 模块。
- [GLSL 着色器](shaders) 处理场景光照、阴影、水面及天气效果。

## 自动化测试

完成编译后，在项目根目录运行全部 8 项测试。

```sh
ctest --test-dir build --output-on-failure
```

[Mechanics.cpp](tests/Mechanics.cpp) 检查路径避障、居民日程、批量采收和节日判定等规则。[其余测试](tests) 覆盖游戏交互、季节变化、剧情、画面显示和开场播放。测试截图和测试存档写入 `build/checks/`，与玩家存档分开存放。

## 第三方库与素材

- [threepp](third_party/threepp-LICENSE) 使用版本 `9a68803`，相关许可见[第三方声明](third_party/threepp-notices.md)。
- 场景数据使用 [Three.js](game/vendor/LICENSE) 0.160.1 的[部分模块](game/vendor/scene-data.js)。
- 人格配色参考 [16Personalities](https://www.16personalities.com/personality-types)，中文字体使用[站酷快乐体](game/vendor/OFL.txt)。
- 开场短片为《一封春日来信》，配乐由 Sound 生成。
