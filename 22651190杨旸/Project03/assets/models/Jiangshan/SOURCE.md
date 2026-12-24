# 北宋 · 王希孟《千里江山图》
故宫博物院藏。画芯图像来自 Wikimedia Commons，来源页标注 Public Domain。
https://commons.wikimedia.org/wiki/File:Wang_Ximeng._A_Thousand_Li_of_Rivers_and_Mountains._%28Complete%2C_51%2C3x1191%2C5_cm%29._1113._Palace_museum%2C_Beijing.jpg

三维装裱为课程展示设计，非文物扫描或原装裱复刻。画面按数字图像比例建模，含题跋，整体宽度不代表原作实测尺寸。左右卷轴、木轴头、包边、背衬及微曲绢面。Y 朝上，正面朝 +Z，横向布展。两款均为静态 OBJ。
 
- Jiangshan.obj 局部鉴赏，采用原图横向 40% 至 60%，仅需 Jiangshan.mtl 和 silk04.jpg、silk05.jpg。建议默认使用。
- Complete.obj 全幅，使用 Complete.mtl 及 silk00.jpg 到 silk09.jpg，按原图从左到右编号，传统观画从右往左。适合放大平移。两版本任选其一。
- 每块纹理保留 16 像素边缘冗余，已在 UV 中处理。逐材质绑定 map_Kd，纹理按 sRGB 加载，开启 mipmap，使用 GL_CLAMP_TO_EDGE。OBJ 的 v=0 对应图像底部。低反射，关闭瓷釉特效。
