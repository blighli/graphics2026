# 云顶之翼

《三维动画与交互技术》期末大作业　　王鹏　22651047

驾驶一架螺旋桨飞机，按顺序穿过六道光环，尽量缩短全程用时。橙色光环标记当前目标，通过后变为绿色。网格航道与云海山谷共用同一条航线，飞行中可以随时切换。

[课程设计报告（PDF）](云顶之翼_课程设计报告.pdf)　[课堂汇报（PPTX，内嵌演示视频）](云顶之翼_汇报.pptx)　[Unity 工程](CloudWings/)

![云海山谷的起飞视角，橙色光环标记第一个目标](Preview/valley.png)

## 运行

1. 使用 Unity Hub 添加本目录下的 `CloudWings` 工程，选择 **Unity 6000.3.31f1**。工程采用 URP 和 Input System，首次打开时请等待包管理器还原依赖并完成资源导入。
2. 在 Project 窗口打开 [Assets/Scenes/FlightTraining.unity](CloudWings/Assets/Scenes/FlightTraining.unity)，点击 Play，再点击 Game 窗口使游戏获得键盘焦点。
3. 按 **F** 观看约 20 秒的自动飞行。通过第一道光环后，观察飞机向右转弯、机翼回平，再按 **M** 切换至云海山谷。按 **R** 回到起点，按空格开始手动飞行。

| 按键 | 操作 |
| --- | --- |
| 空格 | 起飞、暂停、继续，或在结束后重新起飞 |
| A / D 或左右方向键 | 左转、右转。松键后保持航向，机翼逐渐回平 |
| W / S 或上下方向键 | 抬头、低头 |
| Shift | 按住加速，松开恢复巡航速度 |
| F | 开启或退出自动演示。输入转向或俯仰也可手动接管 |
| M | 切换网格航道与云海山谷，保留飞行状态和计时 |
| C / V / H | 分别切换相机视角、机体坐标轴、飞行仪表 |
| R | 回到起点，保留当前布景 |

## 技术实现

- **姿态控制**　[FlightMotor.cs](CloudWings/Assets/Flight/FlightMotor.cs) 独立更新航向和局部滚转。松开转向键后，以当前滚转四元数为起点，经过 0.70 秒球面线性插值恢复水平。按 C 和 V 可从斜后方观察机体坐标轴。
- **速度感知**　[FlightCourse.cs](CloudWings/Assets/Flight/FlightCourse.cs) 控制跟随相机。光环的投影扩张提示接近程度，立柱和远山的运动视差提供速度参照。速度由 16 m/s 增至 25 m/s 时，目标垂直视场角由 53° 增至 61°。
- **场景切换**　[ValleyMesh.cs](CloudWings/Assets/Flight/ValleyMesh.cs) 沿航道生成山体与松林。[ValleyEnvironment.cs](CloudWings/Assets/Flight/ValleyEnvironment.cs) 切换布景和光照，[云海着色器](CloudWings/Assets/Flight/Resources/Valley/Clouds.shader) 沿视线采样云层。
- **穿环判定**　取机身参考点相邻两次位置的连线与环平面的交点。交点距环心不超过 6.2 m 即通过。错过目标或飞出航道边界时，本次飞行结束。场景中的立柱和山体仅作视觉参照。

| 机体坐标系 | 转弯时的机翼倾斜 |
| :---: | :---: |
| ![机体局部坐标轴](Preview/axes.png) | ![网格航道中飞机转弯](Preview/bank.png) |

## 运行验证

在 Windows 11 上使用上述 Unity 版本和 Windows x64 独立播放器验证。自动飞行在两套布景下均通过 6 道光环，固定每秒 30 帧的模拟计时均为 20.23 秒。飞行中切换布景及暂停后切回时，机身位置、姿态、计时和通过数量均保持不变。

如需复查，可在 Unity 的 Build Profiles 中选择 Windows x64，使用已启用的 `FlightTraining` 场景构建。在生成的可执行文件后加上 `-verifyFlight` 参数运行。[FlightCheck.cs](CloudWings/Assets/Flight/FlightCheck.cs) 将自动完成两次飞行、记录相机截图，并在播放器日志中输出 `[FlightCheck] PASS` 或 `FAIL` 后退出。
