# 观物界面字形

[Noto Serif SC](https://github.com/google/fonts/tree/main/ofl/notoserifsc) SemiBold，字重 600。授权见同目录 OFL.txt。通过 Google Fonts CSS2 的 text 参数获取 characters.txt 和 ASCII 32–126 对应的字形子集。

运行只加载 atlas.png、metrics.txt 和 plaques.png。前两者为固定单元格的灰度字形和码点、位置、字宽表。后一张为三块铭牌的刻字遮罩。所有图像以左上角为原点。新增文案需补充字符表并重新生成。

离线烘焙工具为 tools/bake_ui.cpp，编译方法见文件首行注释。在项目根目录运行 build/bake_ui 加子集 TTF 路径。该工具仅在重新生成时需要 macOS CoreText，不参与 CMake 和程序运行。

第五阶段 B 扩展至 321 个字形。scroll.png 为《千里江山图》全幅导航预览，来源与许可见 ../models/Jiangshan/SOURCE.md。tools/bake_scroll.cpp 按 Complete.obj 的纹理顺序读取十段 JPG，依据每段的起始 U 去除两侧各 16 像素冗余，再对 39974 × 1600 画芯进行分区平均采样，生成 2498 × 100 缩略图。运行时不需要离线工具。

第六阶段 A 使用 427 个字形，图集每行 16 格，每格 144 × 144 像素，字形原点为 (20,109)。只提交格内四边各缩进 4 像素的区域，离线工具会校验外围透明留白。绘制类型由独立顶点属性传入，避免用插值后的 UV 判断实色与字形。烘焙命令支持一个完整子集或两个互补子集，例如 `build/bake_ui base.ttf extra.ttf`。两个子集均使用相同字重的 Noto Serif SC。
