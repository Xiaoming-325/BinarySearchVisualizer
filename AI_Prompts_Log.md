# 二分查找可视化演示 · AI 辅助编程记录

**项目负责人**　组长　｜　**工具**　Codex　｜　**环境**　Visual Studio 2026、C++20、EasyX

以下选取三次影响实现的交互。引用块为对话节选，代码块摘自项目，验证结果来自本地编译、测试和界面截图。人工修改记录限于可核实的需求决策、试用反馈与修改要求。具体代码修改和自动化验证由 Codex 执行。

## 一、把设计文档变成可运行的工程

### 提示词原文

> 现在开始在vs中编写代码 你先看一下这个设计文档理解项目需求

随提示词提供的《二分查找可视化演示_需求与设计文档.md》要求先演示冒泡排序，再演示二分查找，支持自动播放、单步操作和日志讲解。[现行设计文档](Project_Requirements_and_Design.md)保留了需求与修订依据。

### AI 输出节选

> 工程将按 C++/EasyX 实现（EasyX 头文件本身仅支持 C++，算法部分仍采用 C 风格过程代码）。我先建立 Visual Studio 解决方案和可独立测试的算法步骤生成模块，再接入界面与动画。

[界面代码](src/main.cpp)在一次演示开始前获取完整步骤列表。

```cpp
GeneratedRun run = BuildVisualization(values, target);
steps_ = std::move(run.steps);
```

### 人工介入与后续修改

组长提供设计材料并指定在 Visual Studio 中开发。遇到环境异常后，他提出“检查一下环境为什么异常”，完成更新后又提出“已完成更新 修复一下”。

Codex 处理了编译器无法识别 `GetTickCount64` 的问题，在[工程配置](BinarySearchVisualizer.vcxproj)中将 `WINVER` 和 `_WIN32_WINNT` 设为 `0x0A00`。算法模块保留独立的测试入口，定位排序或查找问题时无需启动图形窗口。

**验证结果**　Debug 和 Release 的 x64 构建均通过。单独编译算法模块与测试文件后输出 `All algorithm tests passed.`。

## 二、根据试用反馈提高数字和文字的可读性

### 提示词原文

> 感觉数字和文字并不是很清晰 有没有解决办法

### AI 输出节选

> 将字体抗锯齿改为 `ClearType`，减少缩放后的发虚。

### 人工介入与后续修改

组长试用后指出数字和文字不够清晰，将修改重点放在课堂上需要读出的数值、下标和日志。Codex 调整了字号、字重和前景色，并处理了输入框中光标与文字末尾错位的问题。

原先绘制与测量文字使用了不同的字体参数。现在两处共用 `fontSize` 和 `weight`。编辑时优先显示末尾字符，离开输入框后允许长数组分两行显示。

```cpp
SetUiFont(fontSize, weight);
while (!display.empty() && textwidth(display.c_str()) > rect.Width() - 32) {
    display.erase(0, 1);
}
caretX += textwidth(display.c_str()) + 2;
```

**验证结果**　使用 12 个三位数检查[最大长度数组](images/boundary.png)，并用[命中画面](images/readme-search.png)检查同一下标上的边界与中点标记。截图反映本机显示效果，教室投影效果仍需现场确认。

## 三、复查命中计数与区间边界

### 提示词原文

> 浏览下当前项目文件和对话 提出你的见解

### AI 输出节选

> 这里漏掉了 `Action::SearchFound`。

旧版界面遍历已播放的步骤，遇到排序比较或普通查找比较才增加计数。命中时程序直接生成 `SearchFound`，导致最后一次探测未计入界面。默认示例中，算法比较了 25 次，界面只统计到 24 次。

### 人工介入与后续修改

组长要求“先修复之前提出的bug”，再整理文档和打包。Codex 将计数放进[算法模块](src/algorithms.cpp)，在每一步记录当时的累计值。界面读取当前快照，避免重复维护一套计数规则。

```cpp
auto record = [&](VisualStep step) {
    step.target = target;
    step.comparisons = run.comparisons;
    step.swaps = run.swaps;
    run.steps.push_back(std::move(step));
};
```

同时修正了两个容易误导演示的问题。区间收缩时清除已排除的中点，等下一次探测再计算。数组输入无效时隐藏柱图并显示错误原因，以免使用者把默认示例误认为自己的输入。

### 回归验证

| 操作 | 修复后的观察结果 |
| --- | --- |
| 默认数组查找 42 | [命中下标 4](images/readme-search.png)，22 次排序比较加 3 次探测，共 25 次，交换 12 次 |
| 31 与 42 比较后单步前进 | [区间变为 4 至 7](images/narrow.png)，原中点 3 的高亮消失 |
| 默认数组查找 40 | [区间为空](images/miss.png)，low 为 4，high 为 3 |
| 仅输入 1 和 2 | [提示数量不足](images/invalid.png)，不显示默认柱图 |

[自动化测试](tests/algorithms_test.cpp)另用 4 组数组与 8 个目标值组成 32 种组合，逐步核对比较和交换次数、探测位置及最终结果。复现命令见 [README](README.md)。

这次复查说明，单独判断“找到了正确的数”还不足以验证教学演示。每次边界变化后，图中的高亮位置、日志和统计数字都应当与算法当时的状态一致。
