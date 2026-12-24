# 第三方资源与署名

## 展品

- [Bronze Bo Bell](https://sketchfab.com/3d-models/bronze-bo-bell-fc83df984c3848d98138fd52fc368bc7) © artfletch，采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。原始扫描网格、底色贴图均由作者提供。工程从嵌套包整理目录，选择 MTL 对应的 JPG，保留原始几何和纹理。运行时旋转、居中、缩放和重新布光。再分发时保留作者、作品、来源、许可链接和改动说明，不暗示作者背书，不附加限制。许可版本核对自 [Sketchfab 模型元数据](https://api.sketchfab.com/v3/models/fc83df984c3848d98138fd52fc368bc7)。
- [Jar with Lion-Head Handles，1962.154](https://www.clevelandart.org/art/1962.154)，Cleveland Museum of Art，[CC0](https://creativecommons.org/publicdomain/zero/1.0/)。保留来源便于追溯。将馆方 mobile GLB 转为 OBJ、MTL 和颜色纹理，转换 UV、调整尺度、简化材质。见 assets/models/YuanJar/SOURCE.md 和[馆方记录](https://openaccess-api.clevelandart.org/api/artworks/1962.154)。
- 北宋王希孟《千里江山图》，故宫博物院藏。画芯取自 [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Wang_Ximeng._A_Thousand_Li_of_Rivers_and_Mountains._%28Complete%2C_51%2C3x1191%2C5_cm%29._1113._Palace_museum%2C_Beijing.jpg)，该页面标为公有领域，异地再利用需留意当地对忠实翻拍的规定。课程制作部分为画卷几何、装裱、分段与导航缩略图。参见 assets/models/Jiangshan/SOURCE.md。

上述扫描资产与原画不属于学生原创模型或绘画。场景几何、布光、着色、交互、中文排版与运行逻辑为本工程实现。

## 字体和代码

- [Noto Serif SC](https://github.com/google/fonts/tree/main/ofl/notoserifsc)，Noto 项目，SIL OFL 1.1。使用 600 字重离线生成字形子集与铭牌遮罩，保留 assets/ui/OFL.txt 的全部版权与许可。字体本身不可单独售卖，分发字体或其衍生字体时须遵守 OFL 和保留名称约定。
- [GLFW](https://www.glfw.org/)，Marcus Geelnard、Camilla Löwy 等，zlib/libpng。仅随附构建所需源码目录，未修改库代码。保留 third_party/glfw/LICENSE.md，不歪曲来源，修改版须明确标识。
- [GLM](https://github.com/g-truc/glm)，G-Truc Creation，按 MIT 使用，保留 third_party/glm/copying.txt 的版权和许可。
- [stb_image](https://github.com/nothings/stb)，Sean Barrett 等，按 MIT 使用，保留 third_party/stb/stb_image.h 内许可。
- [GLAD 2.0.8](https://github.com/Dav1dde/glad/tree/v2.0.8)，David Herberth 等。随附的是生成的 OpenGL 3.3 Core 加载代码，文件头标明 (WTFPL OR CC0-1.0) AND Apache-2.0。选用 CC0-1.0 与 Apache-2.0，附 licenses/Apache-2.0.txt。Khronos Group 规范数据与平台头文件保留原声明，见 external/glad/include/KHR/khrplatform.h 和 [生成器授权说明](https://github.com/Dav1dde/glad/blob/v2.0.8/LICENSE)。未修改生成文件。
