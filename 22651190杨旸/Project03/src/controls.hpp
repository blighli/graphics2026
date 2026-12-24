#pragma once
#include <string_view>
namespace controls {
struct Binding { std::u32string_view key, action; };
constexpr Binding room[]={
 {U"W A S D",U"漫游移动"},{U"Shift",U"加速"},{U"鼠标",U"环顾展厅"},
 {U"E",U"鉴赏当前文物"},{U"Tab",U"进入鉴赏模式"},{U"H",U"开关真实阴影"},{U"R",U"重置入口视角"}};
constexpr Binding capture[]={{U"Esc",U"释放鼠标"},{U"鼠标左键",U"恢复漫游"},{U"再次 Esc",U"退出程序"}};
constexpr Binding help{U"F1",U"显示或隐藏帮助"};
constexpr Binding object[]={{U"左键拖动",U"旋转"},{U"右键拖动",U"平移"},{U"滚轮",U"缩放"}};
constexpr Binding scroll[]={{U"左键拖动",U"平移画卷"},{U"右键拖动",U"旋转画卷"},{U"滚轮",U"缩放"}};
constexpr Binding browse[]={{U"F",U"局部与全卷切换"},{U"点击缩略图",U"快速定位"},{U"拖动导航框",U"连续浏览"},{U"T / 点击",U"展开或收起作品介绍"}};
constexpr Binding view[]={{U"A",U"自动旋转"},{U"Space",U"暂停或恢复旋转"},{U"I",U"沉浸式欣赏"}};
constexpr Binding change[]={{U"← / →",U"切换展品"},{U"点击箭头",U"切换展品"},{U"Esc / Tab",U"返回展厅"}};
constexpr Binding lights[]={{U"1–4",U"独立光源控制"},{U"0",U"关闭直接光源"},{U"[ / ]",U"调节光照强度"},{U"B",U"单灯与四灯对比"},{U"L",U"恢复默认灯光"}};
}
