# 期末大作业：OceanLab 实时海洋与天气渲染

## 目录说明

- `OceanLab/`：Unity 2022.3 LTS（URP 14.0.12）工程，固定海岸视角，实时渲染太阳轨迹、晴空、透明海水、体积云、雨丝与海雾。
  - `Assets/OceanLab.cs`：主控制器。控制时间 / 太阳轨迹、浪幅、天气预设、调色，并把参数写入全局 Shader 变量；`CreateGrid` 生成 320×300 海面网格（近处加密），`OnGUI` 绘制控制面板，`AdditionalWaterAbsorption` 把海水调色转换为附加吸收系数。
  - `Assets/OceanColorPicker.cs`：调色面板（色相条 + 颜色方块 + 预设色块）。
  - `Assets/Optics.hlsl`：球形大气单次散射（`skyLight`、`lightDepth`、`directSunlight`），地球半径 6371 km、大气顶 6471 km，16 段视线 × 8 段太阳光路。
  - `Assets/Atmosphere.shader`：天空合成大气散射、云图与太阳圆盘（`fwidth` 抗锯齿）。
  - `Assets/Surface.shader`：Gerstner 海浪（`swell` / `vert`，两组涌浪 + 三组短波 + 四层细波噪声）、菲涅尔天空反射、GGX 碎光（`sunGlitter`）、水下折射 / 解析海底（`seabedDistance`）、水体入散射与沙底焦散（`waterLight`）、远海细节级别过渡（32–108 m）。
  - `Assets/VolumeClouds.cs`：管理云方向图（768×288 ARGBHalf，`UpdateAtlas`）与云漂移时间。
  - `Assets/Resources/VolumeCloudAtlas.shader`：体积云方向图步进（积云 80 中点 / 阴云 48 中点，自阴影 9 / 6 样本，双 HG 相函数）；`towerSunDepth`。
  - `Assets/CloudLookup.hlsl`：方向图采样与云透射（`sampleCloud`、`cloudSunTransmission`）。
  - `Assets/RainStreaks.cs`：生成 2900 张雨丝四边形的单个网格（`CreateMesh`）；`Assets/Resources/RainStreaks.shader` 在顶点着色器里循环下落、拉长并做亚像素覆盖处理，片元阶段与海雾相乘。
  - `Assets/RainWeather.hlsl`：指数高度雾（尺度高度 7.5 m）与雨雾透射（`rainMistTransmission`）。
  - `Assets/Resources/CloudVolumes/TowerCumulus.bytes`、`RainCloud.bytes`：离线烘焙的 R8 三维云密度（224×96×192 积云塔、112×48×112 阴云）。
  - `Assets/Editor/OceanSetup.cs`：菜单 `Ocean → Open demo`；首次导入自动创建并打开 `Assets/Ocean.unity`。`OceanBuild.cs`：Windows x64 打包（1280×720 窗口）。
  - `Assets/README.md`：两分钟演示流程、从公式到代码的说明与各页参数解释。
- `OceanLab/Tools/bake_clouds.py`：用 NumPy 重烘焙积云塔与阴云两张三维密度纹理（`tower_volume`、`rain_volume`），写入 `Assets/Resources/CloudVolumes/`。
- `OceanLab/Packages/`、`OceanLab/ProjectSettings/`：URP 14.0.12 依赖与工程设置（线性色彩空间、Windows x64）。
- `实验报告.pdf`：完整报告（系统结构、太阳轨迹与大气散射、海浪与反射、水下光照、体积云、雨丝与雾、调色、验证与局限、源码导航）。

## 运行方式

用 Unity Hub 把 `OceanLab/` 文件夹（包含 Assets、Packages、ProjectSettings）添加为项目，选择 Unity 2022.3 LTS（2022.3.62f3c1）打开；首次导入需要联网解析 URP 14。脚本编译后会自动创建场景，也可通过菜单 `Ocean → Open demo` 打开 `Assets/Ocean.unity`，按 Play 后才会生成海面几何体；若没有画面请切到 Game 视图。已打包的 `OceanDemo.exe` 可直接运行（1280×720 窗口）。

## 两分钟演示操作

演示控制面板位于左下角，可用 `Hide controls` 收起、再点 `Controls` 打开。面板顶部为时间滑块（06:00–18:00）与 `Sunrise / Noon / Sunset / Play sun path`，下面是海面浪幅滑块，再往下是 `Water / Sky / Weather / Palette` 四个分页，底部为 `Pause waves / Resume waves`。

| 操作 | 功能 |
| --- | --- |
| 时间滑块 / `Play sun path` | 拖动到任意时间，或让太阳沿圆弧自动走过 06:00–18:00（约 45 秒） |
| `Sunrise` / `Noon` / `Sunset` | 定位到 06:30 / 12:00 / 17:30 |
| `Wave amplitude` | 0–1.5 倍浪幅；拉到 0 得到平静水面，再点 `Resume waves` 对比碎高光 |
| Water：`Water in-scattering` / `Sandy bottom` | 分别开关水体入散射与沙底反射（关闭入散射时消光保持不变） |
| Water：`Glass sea` / `Deep sea` | 清澈浅水 / 深水预设；`Particle density`（0–3）与 `Base depth`（1–35 m）单独调节 |
| Sky：`Rayleigh` / `Mie` / `Fresnel sky reflection` / `GGX sun glint` | 分别开关瑞利、气溶胶散射、菲涅尔天空反射与 GGX 太阳碎光 |
| Weather：`Clear` / `Cumulus tower` / `Rain sky` | 无云 / 积云塔 / 阴雨天气三种预设；`Cloud density` 调体积密度，`Pause cloud drift` 固定云形 |
| Weather（Rain sky）：`Rain intensity` / `Rain streaks` / `Sea mist` | 雨量同时调节可见雨滴数与雾消光；雨丝与海雾可单独关闭对比 |
| Palette：`Sunlight` / `Seawater` | 阳光色（太阳、天空、云、海面高光与水下直射）与海水色（附加透射/吸收）；预设色块 + 色相条 + 颜色方块细调 |
| Palette（Sunlight）：`Sun diameter` | 太阳圆盘视角直径 0.5°–4.0°，默认 2.1° |

## 环境与构建

| 项目 | 数值 |
| --- | --- |
| 引擎 | Unity 2022.3.62f3c1（2022.3 LTS），URP 14.0.12 |
| 平台 | Windows x64，线性色彩空间 |
| 分辨率 | 编辑器建议 1280×720 Game 视图；打包窗口 1280×720，可调整大小 |
| 场景单位 | 米；平均海平面 y = 0；相机 (0, 3, 0) 朝 +Z；垂直视场 62° |
| 主要渲染阶段 | 更新环境 → 更新云方向图 → 绘制天空与海面 → 绘制雨丝 |

重新烘焙云纹理：`python Tools/bake_clouds.py`（需要 Python 3 与 NumPy，无其他依赖）。重新打包：在 Unity 中调用 `OceanBuild.Windows()`，输出到上级目录的 `../OceanDemo/OceanDemo.exe`（不随仓库提交）。

## 实现要点（对应 `OceanLab/Assets/README.md`）

- **大气**：距离以千米计；分子尺度高度 8 km、气溶胶 1.2 km，RGB 分子散射系数 (0.0058, 0.0135, 0.0331) km⁻¹，气溶胶 0.004 km⁻¹（消光 1.1 倍）；瑞利相函数与 g = 0.78 的 HG 相函数；沿视线 16 个中点、每点沿太阳 8 个中点，两段光学厚度相乘。关闭瑞利 / 米氏只影响入散射项，不改变直射光透射率。
- **太阳轨迹**：在投影平面 z = 1 上用水平半跨度 a 与拱高 h 定圆，R = (a² + h²)/2h，θ = (2u − 1)θm，l = norm(R sinθ, max(0, h + R(cosθ − 1)), 1)；演示时间并非天文时间。
- **海浪**：两组相位沿波峰弯曲的 Gerstner 涌浪（λ 9.1 m、6.2 m）加三组短波（3.8、2.5、1.6 m），ω = √(9.81k)，高度加二次谐波收尖浪峰，水平位移压向浪峰；法线由两个偏导叉积得到，雅可比行列式 J 识别浪尖；四层二维单纯形噪声按像素覆盖过滤；沿相机 +Z 在 32–108 m 平滑过渡到平面倒影与均匀介质散射。
- **反射与高光**：F₀ = 0.0204，Schlick 菲涅尔；GGX 分布 D 与 Smith 几何项 G，三尺度稀疏亮点近似毛细波反光，低太阳时 α 由约 0.039 增至约 0.073。
- **水下**：折射率 1.333 的 Snell 折射；解析海底 H(z) = H₀ + 0.055z + 0.37q²/(q + 11)（q = max(0, z − 6.5)），牛顿迭代 5 次求海底距离（夹在 0.05–160 m）；均匀水体单次散射解析积分 L = J·σs·P(μ)·[1 − e^(−kD)]/k，k = σt(1 + dv/dl)，HG g = 0.48；沙底 Lambert 漫反射叠加程序化焦散亮纹，浪尖加约 1.25 m 短光程透光近似。
- **体积云**：椭球隐式场平滑并集 + 三维值噪声，离线烘焙为 R8 三维纹理；积云 80 中点 / 阴云 48 中点，σc = 0.0072 m⁻¹，T < 0.008 提前停止；积云自阴影 9 个非等距样本、阴云 6 个；双 HG（g = 0.57 / −0.20，权重 0.68 / 0.32）；结果写入 768×288 ARGBHalf 方向图并生成 Mip。
- **雨与雾**：2900 张雨丝四边形，深度约 2.9–61.9 m，下落速度 10–17 m/s，窄于一个像素时增宽并降低不透明度；高度雾密度 e^(−y/7.5)，Beer–Lambert 透射 Tfog = e^(−κ(I)ρ̄d)，κ(I) = I(0.010 + 0.022I)。
- **调色**：阳光 sRGB → 线性后乘入太阳与天空源项；海水色为 5.5 m 参考路径上的附加透射，Δσa = −log(max(0.035, c))/5.5；最终线性 HDR 合成后做 ACES 风格拟合色调映射。

## 验证与局限

对照均在固定机位、时间或波浪时刻下切换单个开关完成（详见 `实验报告.pdf` 表 1）：太阳位置与碎光随 06:30 / 12:00 / 17:30 移动，雨天无可辨认太阳圆盘且碎光、焦散消失，海雾使中远海变化大于近景，放大太阳时海面像素一致，调海水时天空像素一致。

当前为单次散射与经验补光；海底是解析曲面；晴天云遮挡用当前机位方向近似；浪尖补光、焦散、碎光含实时显示近似；未包含雨滴落水溅水与涟漪、天空多次散射、光谱积分以及任意水下物体折射。未记录统一条件下的 GPU 帧时间，不能从截图推导性能。
