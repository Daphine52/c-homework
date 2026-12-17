# 校园配送机器人寻路系统

基于 C++17 的校园配送机器人寻路系统，包含控制台版与 Windows 图形界面版。核心算法为 A*，同时实现 Dijkstra 和 BFS，并支持加权地形、搜索过程回放和地图文件读写。

## 功能

- 新建、显示、编辑二维网格地图
- 设置/取消障碍物，设置起点和终点
- 地图文件保存与加载
- A*、Dijkstra、BFS 三种寻路算法
- 输出路径坐标、路径长度、扩展节点数和生成节点数
- 在控制台地图上叠加显示路径
- 三种算法结果对比（加权地图自动跳过 BFS）
- 加权地形：道路/草地/减速带/泥地，进入代价分别为 1/2/3/5
- 同时统计路径步数与路径代价
- 保存最近一次寻路结果
- 控制台逐帧回放和 Windows 图形界面自动/单步回放
- 对空数据、非法输入、文件不存在、无效地图和不可达情况进行处理

## 目录结构

```text
campus_robot_pathfinding/
├── include/
│   ├── model.hpp          # 地图和坐标数据结构
│   ├── pathfinding.hpp    # 算法接口和结果结构
│   └── storage.hpp        # 文件读写接口
├── src/
│   ├── model.cpp          # 地图合法性检查
│   ├── pathfinding.cpp    # A*、Dijkstra、BFS
│   ├── storage.cpp        # 地图和结果文件读写
│   └── main.cpp           # 控制台菜单与交互
├── gui/
│   └── main_gui.cpp       # Win32 图形界面
├── tests/
│   └── test_main.cpp      # 自动化测试
├── data/
│   ├── sample_map.txt     # 等代价示例地图
│   ├── weighted_campus.txt# 加权校园示例地图
│   ├── narrow_map.txt     # 狭长通道
│   └── unreachable_map.txt# 不可达地图
├── reports/
│   └── 实验报告.md
├── CMakeLists.txt
└── README.md
```

## 构建与运行

`bin/` 中包含已在 Windows x64、MSVC C++17 环境下编译的程序，可直接双击运行。若需自行构建，使用以下方式。

### 方式一：Visual Studio

1. 使用 Visual Studio 打开本目录。
2. 选择“打开本地文件夹”，等待 CMake 配置完成。
3. 将启动项目设置为 `campus_robot`。
4. 编译并运行。

### 方式二：CMake

需要 CMake 3.16 以上和支持 C++17 的编译器。

```bash
cmake -S . -B build
cmake --build build --config Release
```

Windows 下可执行文件通常位于：

```text
build/Release/campus_robot.exe
build/Release/pathfinding_tests.exe
```

### 运行图形界面

直接双击 `bin/campus_robot_gui.exe`，或设置 CMake 启动项目为 `campus_robot_gui`。图形版仅支持 Windows，使用系统自带 Win32 API，无第三方运行库。

- 左键拖动：按当前画笔绘制地形
- 右键：设置起点
- Shift + 右键：设置终点
- 算法下拉框：选择 A*、Dijkstra 或 BFS
- 开始寻路：记录搜索帧并显示首帧
- 自动回放/暂停、上一帧、下一帧、回到首帧：控制回放
- 鼠标滚轮：向前或向后逐帧查看
- 蓝色：已扩展节点；橙色：开放集合；红色：最终路径

### 运行测试

```bash
./build/Release/pathfinding_tests.exe
```

或使用 CTest：

```bash
ctest --test-dir build -C Release --output-on-failure
```

## 快速演示

1. 启动 `campus_robot.exe`。
2. 选择 `2`，加载 `data/sample_map.txt`。
3. 选择 `6` 运行 A*。
4. 选择 `9` 对比 A*、Dijkstra 和 BFS。
5. 选择 `10`，将寻路结果保存到文件。
6. 选择 `11` 回放最近一次搜索，按提示输入每帧延时。
7. 选择 `5 → 5` 设置地形，或在控制台选择 `2` 加载 `data/weighted_campus.txt`，再对比 A* 与 Dijkstra。

加权地图的 BFS 会被明确拒绝，因为 BFS 只能保证等代价图的最短性。

## 地图文件格式

```text
GRID_MAP 2
宽度 高度
起点x 起点y
终点x 终点y
第0行格子数据
第1行格子数据
...
```

格子编号：`0` 道路（进入代价 1）、`1` 障碍物、`2` 草地（代价 2）、`3` 减速带（代价 3）、`4` 泥地（代价 5）。坐标从 `0` 开始，只允许上下左右移动。进入格子时累加该格代价，起点不计代价。读取时仍兼容旧版 `GRID_MAP 1`，但旧版仅允许 `0/1`；保存统一使用 `GRID_MAP 2`。

寻路结果保存为 `SEARCH_RESULT 2`，额外记录加权标记、路径步数和回放帧数。结果文件用于留档，当前回放读取的是内存中的搜索记录，不提供结果文件重新导入。

## 已知限制

- 图形界面仅支持 Windows，控制台版可跨平台编译。
- 不支持斜向移动，最大地图尺寸为 `200 x 200`。
- 回放帧包含开放集合快照，大地图逐帧记录会占用更多内存。
- 尚未加入搜索节点数上限或超时机制。
