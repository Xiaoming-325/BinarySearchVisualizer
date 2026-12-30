# 从无序到有序 · 二分查找可视化演示

**计算机科学基础概念可视化探索｜Windows x64 · C++20 · EasyX**

在八个数字中查找 `42`，为什么比较了三个位置就能确定答案？本程序先用冒泡排序建立有序数组，再用二分查找逐步排除候选区间。左侧保留原始输入和最近四条日志，右侧同步显示每一步的数组、下标与判断依据。

[需求与设计](Project_Requirements_and_Design.md) · [AI 辅助编程记录](AI_Prompts_Log.md) · [算法源码](src/algorithms.cpp) · [测试用例](tests/algorithms_test.cpp)

## 一、快速运行

1. 在 64 位 Windows 10 或 11 上完整解压提交包，双击根目录的 **二分查找可视化.exe**。运行随包版本无需安装 Visual Studio 或 EasyX。
2. 保留默认输入，点击“开始”。看到“二分查找过程”后点击“暂停”，再用“单步”观察每次比较。
3. 再试一次。点击目标值输入框，按 `Delete` 清空，输入 `40` 后按 `Enter`。观察区间如何变空。

## 二、演示过程

### 先排序

输入 `42, 8, 79, 23, 15, 68, 31, 56`。橙色表示正在比较，红色表示刚交换的相邻元素，浅绿色表示已确定位置的后缀。图中 79 刚与 23 交换，向右移动了一位。

![第 6 步，交换下标 2 和 3 的元素](images/readme-sort.png)

### 再查找

排序后的数组为 `8, 15, 23, 31, 42, 56, 68, 79`。**下标从 0 开始，结果对应排序后的数组。**

| 当前区间 | 中点与数值 | 判断 | 下一步 |
| --- | --- | --- | --- |
| [0, 7] | a[3] = 31 | 31 < 42 | 排除下标 0 至 3 |
| [4, 7] | a[5] = 56 | 56 > 42 | 排除下标 5 至 7 |
| [4, 4] | a[4] = 42 | 42 = 42 | 在下标 4 命中 |

![第一次比较后只剩右半区，灰色元素已排除](images/narrow.png)

默认示例共 42 个播放步骤，其中排序比较 22 次、交换 12 次，查找探测 3 次。左侧“比较”累计为 **25 次**。更新边界、初始化和显示结果也会占用演示步骤，步骤数与比较次数含义不同。

![下标 4 命中，比较共 25 次，交换 12 次](images/readme-search.png)

## 三、输入和操作

- **数组**可输入 4 至 12 个整数，每个数在 1 至 999 之间。支持中英文逗号、空格和重复值。
- **目标值**为 0 至 999 的整数。若有多个相同的值，返回二分过程中首先命中的位置。
- **调速**时拖动滑块，向右加快。编辑输入会暂停播放，修改内容会清除旧进度。

| 操作 | 键盘 |
| --- | --- |
| 开始、暂停或继续 | 输入框外按 `Space` 或 `Enter` |
| 单步前进 | 输入框外按 `→` |
| 恢复默认数组和目标值 | 输入框外按 `R` |
| 切换输入框 | `Tab` |
| 删除末尾字符或清空当前框 | `Backspace` 或 `Delete` |
| 确认输入并播放 | 输入框内按 `Enter` |
| 离开输入框并暂停 | `Esc` |

## 四、从源码构建与测试

使用 Visual Studio 2026，安装“使用 C++ 的桌面开发”、MSVC v145、Windows SDK 及 [EasyX](https://easyx.cn/)（本项目使用 26.10.25）。打开 [解决方案](BinarySearchVisualizer.sln)，选择 `Release | x64`，按 `Ctrl + F5`。若提示找不到 `graphics.h` 或 `EasyXw.lib`，请检查 EasyX 是否安装到了当前 VS 实例。

也可在 **x64 Developer PowerShell** 中进入项目根目录构建。

```powershell
msbuild .\BinarySearchVisualizer.sln /p:Configuration=Release /p:Platform=x64
& '.\bin\x64\Release\二分查找可视化.exe'
```

算法测试可单独编译，无需启动图形窗口。以下临时目录设置仅影响当前 PowerShell 会话。

```powershell
$env:TMP = (Resolve-Path .\tests).Path
cl.exe /nologo /std:c++20 /utf-8 /EHsc /W4 src/algorithms.cpp tests/algorithms_test.cpp /Fe:tests/algorithms_test.exe /Fo:tests\
.\tests\algorithms_test.exe
```

通过时输出 `All algorithm tests passed.`。测试覆盖输入范围、命中和未命中、重复值、边界更新与逐步计数。

## 五、代码与文档

| 文件 | 阅读重点 |
| --- | --- |
| [algorithms.h](src/algorithms.h) | 一步演示需要保存哪些信息 |
| [algorithms.cpp](src/algorithms.cpp) | 输入校验、冒泡排序、闭区间二分查找、累计统计 |
| [main.cpp](src/main.cpp) | 读取键鼠消息、定时播放、绘制柱形与日志 |
| [需求与设计](Project_Requirements_and_Design.md) | 算法依据、验收用例、原定分工与修订说明 |
| [AI 辅助编程记录](AI_Prompts_Log.md) | 三次交互、AI 输出节选和验证结果 |

## 六、GitHub 仓库与版本记录

**仓库地址**　[https://github.com/Xiaoming-325/BinarySearchVisualizer](https://github.com/Xiaoming-325/BinarySearchVisualizer)

主分支为 `main`。仓库提供 Visual Studio 工程、源码、测试和文档。提交包另附可直接运行的 Windows 程序。

### 克隆项目并查看提交

```powershell
git clone https://github.com/Xiaoming-325/BinarySearchVisualizer.git
cd BinarySearchVisualizer
git log --oneline --graph --all
```

### Git 记录

项目由组长独立开发，完成首版后开始使用 Git 管理版本。公开记录从导入现有工程开始，未形成多人分支、Pull Request 审查或合并冲突记录。

| 记录 | 内容 |
| --- | --- |
| [`1f682d5`](https://github.com/Xiaoming-325/BinarySearchVisualizer/commit/1f682d55260becba99e964e4b474de5b28b88ac1) | 导入二分查找可视化现有版本，包含 VS 工程、测试和课程文档 |
| [README 更新记录](https://github.com/Xiaoming-325/BinarySearchVisualizer/commits/main/README.md) | 补充仓库地址、克隆命令和 Git 记录 |

[查看主分支全部提交](https://github.com/Xiaoming-325/BinarySearchVisualizer/commits/main/)

## 七、贡献与分工

**项目负责人及实际完成人：组长**。由组长确定题目和需求、提供设计材料、提出界面反馈并组织交付，使用 Codex 辅助完成代码生成、调试、测试及文档整理。六人原定分工见[设计文档](Project_Requirements_and_Design.md)。

## 八、开源协议

本项目采用 [MIT License](LICENSE)。EasyX 等第三方组件遵循各自的许可条款。
