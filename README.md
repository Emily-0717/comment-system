# 模拟抖音评论系统（C 语言）

用**多叉树（N-ary Tree）**模拟抖音评论区：主评论构成森林，每条评论可以有多个回复，最多 3 层嵌套。

## 功能

| 编号 | 功能 | 说明 |
|---|---|---|
| 1 | 添加主评论 | 新评论挂在森林里，深度 0 |
| 2 | 添加回复 | 指定父评论 ID，超过 3 层拒绝 |
| 3 | 显示所有评论 | 前序遍历，用缩进体现层级 |
| 4 | 查找评论 | 子菜单：按 ID 查找（DFS）、按作者查找 |
| 5 | 删除评论 | 级联删除该评论及其所有回复 |
| 6 | 点赞评论 | 点赞数 +1 |
| 7 | 统计信息 | 主评论数、总评论数、平均回复数、最大层级数 |
| 0 | 退出 | 释放全部动态内存 |

## 数据结构

```c
CommentNode                     CommentSystem
├── id                           ├── rootComments（主评论指针数组）
├── content[512]                 ├── rootCount / rootCapacity
├── author[64]                   └── nextId
├── timestamp
├── likeCount
├── parent                       ← 父节点指针（主评论为 NULL）
├── children（子节点指针数组）
├── childCount / childCapacity
└── depth
```

选多叉树而不是二维数组或二叉树：每个评论的回复数量不定，二叉树的左右孩子语义不符，二维数组无法表达任意深度的父子关系。

## 编译与运行

```bash
cd comments
gcc -Wall -Wextra -std=c11 -o comment_system comment_system.c
./comment_system
```

Windows（MinGW / Dev C++）：

```bash
gcc comment_system.c -o comment_system.exe
comment_system.exe
```

## 文件结构

```
.
├── comments/
│   └── comment_system.c   # 全部代码（约 800 行）
└── 测试记录.md             # 第十阶段测试清单与结果
```

## 核心函数

| 分组 | 函数 |
|---|---|
| 基本操作 | `createCommentNode`、`addReply`、`initCommentSystem`、`addRootComment` |
| 遍历 | `displayComment`（前序）、`postOrderTraverse`（后序）、`displayAllComments` |
| 查找 | `findCommentById`、`findCommentInSystem`、`findCommentsByAuthor` |
| 删除 | `removeFromParent`、`deleteComment`、`deleteCommentFromSystem` |
| 统计与辅助 | `countAllComments`、`countTotalComments`、`getTreeDepth`、`likeComment`、`inputCommentInfo` |
| 菜单 | `showMainMenu`、`showSearchMenu` |

## 实现要点

- **动态数组扩容**：子节点数组与主评论数组都从 4 个容量开始，满了按 2 倍 `realloc`，失败时保留原数组。
- **深度限制**：`addReply` 检查 `parent->depth >= MAX_DEPTH`，抖音规则是主评论 + 3 层回复。
- **防环与防重复挂载**：添加回复时检查目标节点是否已在别处有父节点、父节点是否在自己的祖先链上。
- **级联删除**：从后往前遍历子节点再删自己，父数组元素前移填补空位，父指针置空。
- **安全输入**：整行读取 + `strtol` 解析，兼容 `\r\n`，遇到非数字和 EOF 都不会空转。
- **中文对齐**：按 UTF-8 显示宽度补齐作者列，中英文混排时各列对齐。

## 开发阶段

代码按文档十个阶段分阶段提交，`git log` 可以看到从常量定义、结构体、树操作、遍历、查找、删除、统计、菜单到主程序整合的完整过程。
