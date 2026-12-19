/**
 * 模拟抖音评论系统
 * 数据结构：多叉树（N-ary Tree），主评论构成森林
 * 已完成：第一阶段（常量定义）、第二阶段（结构体）、第三阶段（基本操作）、
 *         第四阶段（遍历显示）
 */

#include <stdio.h>   // 用于输入输出（printf, scanf, fgets等）
#include <stdlib.h>  // 用于动态内存分配（malloc, free, realloc）
#include <string.h>  // 用于字符串操作（strcpy, strcmp, strlen等）
#include <time.h>    // 用于时间戳生成（time）

#define MAX_CONTENT_LEN 512       // 评论内容最大长度
#define MAX_AUTHOR_LEN 64         // 作者名称最大长度
#define MAX_DEPTH 3               // 最大嵌套深度（抖音限制3层）
#define INIT_CHILDREN_CAPACITY 4  // 初始子节点数组容量
#define INDENT_UNIT "  "          // 每层缩进的字符串（2个空格）
#define AUTHOR_COLUMN_WIDTH 10    // 显示时作者名占用的列宽（不足补空格，保证各列对齐）

/* ==================== 数据结构定义 ==================== */

// 评论节点结构体（多叉树节点）
typedef struct CommentNode {
    int id;                         // 评论ID（唯一标识）
    char content[MAX_CONTENT_LEN];  // 评论内容
    char author[MAX_AUTHOR_LEN];    // 作者名称
    time_t timestamp;               // 时间戳
    int likeCount;                  // 点赞数

    // 树结构部分
    struct CommentNode* parent;     // 父节点指针（NULL表示主评论）
    struct CommentNode** children;  // 子节点数组（动态分配）
    int childCount;                 // 当前子节点数量
    int childCapacity;              // 子节点数组容量
    int depth;                      // 嵌套深度（0表示主评论）
} CommentNode;

// 评论系统结构体（管理所有评论）
typedef struct {
    CommentNode** rootComments;     // 主评论数组（森林）
    int rootCount;                  // 主评论数量
    int rootCapacity;               // 主评论数组容量
    int nextId;                     // 下一个可用的评论ID
} CommentSystem;

/* ==================== 内部工具函数 ==================== */

// 限长拷贝字符串，src 为 NULL 时写入空串（避免 %s 传 NULL 的未定义行为）
static void copyText(char* dest, size_t size, const char* src) {
    snprintf(dest, size, "%s", (src == NULL) ? "" : src);
}

// 扩展节点指针数组容量：首次分配 INIT_CHILDREN_CAPACITY，之后按 2 倍增长。成功返回1
static int growNodeArray(CommentNode*** array, int* capacity) {
    if (array == NULL || capacity == NULL || *capacity < 0) {
        return 0;
    }

    int newCapacity = (*capacity == 0) ? INIT_CHILDREN_CAPACITY : (*capacity) * 2;

    // realloc 失败时原数组保持有效，不能直接覆盖指针
    CommentNode** resized = (CommentNode**)realloc(
        *array,
        (size_t)newCapacity * sizeof(CommentNode*)
    );

    if (resized == NULL) {
        printf("内存扩展失败！\n");
        return 0;
    }

    *array = resized;
    *capacity = newCapacity;
    return 1;
}

// 判断 node 是否为 ancestor 的祖先链上成员（防止挂出环）
static int isOnAncestorChain(const CommentNode* ancestor, const CommentNode* node) {
    for (const CommentNode* cur = ancestor; cur != NULL; cur = cur->parent) {
        if (cur == node) {
            return 1;
        }
    }
    return 0;
}

// 计算 UTF-8 字符串在终端里的显示宽度（中文等全角字符占 2 列，英文数字占 1 列）
static int textDisplayWidth(const char* text) {
    if (text == NULL) {
        return 0;
    }

    int width = 0;
    const unsigned char* p = (const unsigned char*)text;

    while (*p != '\0') {
        int charLen = 1;
        int charWidth = 1;

        if ((*p & 0x80) == 0x00) {          // ASCII：1 字节
            charLen = 1;
        } else if ((*p & 0xE0) == 0xC0) {   // 2 字节（欧洲字母等）
            charLen = 2;
        } else if ((*p & 0xF0) == 0xE0) {   // 3 字节（中日韩文字）
            charLen = 3;
            charWidth = 2;
        } else if ((*p & 0xF8) == 0xF0) {   // 4 字节（emoji 等）
            charLen = 4;
            charWidth = 2;
        }

        // 末尾被截断的多字节字符按实际剩余字节跳过，避免越界
        for (int i = 1; i < charLen; i++) {
            if (p[i] == '\0') {
                charLen = i;
                break;
            }
        }

        width += charWidth;
        p += charLen;
    }

    return width;
}

// 打印缩进（level 层，每层 INDENT_UNIT）
static void printIndent(int level) {
    for (int i = 0; i < level; i++) {
        printf("%s", INDENT_UNIT);
    }
}

// 打印作者名并补空格到固定列宽，使后面的内容各列对齐
static void printAuthorPadded(const char* author) {
    printf("%s", author);

    int pad = AUTHOR_COLUMN_WIDTH - textDisplayWidth(author);
    while (pad-- > 0) {
        printf(" ");
    }
}

/* ==================== 第三阶段：树的基本操作 ==================== */

// 创建新的评论节点
CommentNode* createCommentNode(int id, const char* content, const char* author) {
    CommentNode* node = (CommentNode*)malloc(sizeof(CommentNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    // 初始化基本字段
    node->id = id;
    copyText(node->content, sizeof(node->content), content);
    copyText(node->author, sizeof(node->author), author);
    node->timestamp = time(NULL);
    node->likeCount = 0;

    // 初始化树结构字段
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;
    node->depth = 0;

    return node;
}

// 添加回复（建立父子关系）
int addReply(CommentNode* parent, CommentNode* reply) {
    if (parent == NULL || reply == NULL) {
        printf("参数为空，无法添加回复！\n");
        return 0;
    }

    // 一个节点只能有一个父节点，避免同一节点被多次挂载
    if (reply->parent != NULL) {
        printf("该评论已有父节点，不能重复添加！\n");
        return 0;
    }

    // 父节点不能是自己或自己的后代，否则形成环
    if (isOnAncestorChain(parent, reply)) {
        printf("不能把评论添加到它自己的子节点下！\n");
        return 0;
    }

    // 检查深度限制
    if (parent->depth >= MAX_DEPTH) {
        printf("超过最大嵌套深度（%d层）！无法添加回复。\n", MAX_DEPTH);
        return 0;
    }

    // 检查是否需要扩展数组
    if (parent->childCount >= parent->childCapacity) {
        if (!growNodeArray(&parent->children, &parent->childCapacity)) {
            return 0;
        }
    }

    // 建立父子关系
    parent->children[parent->childCount] = reply;
    reply->parent = parent;
    reply->depth = parent->depth + 1;
    parent->childCount++;

    printf("回复添加成功！\n");
    return 1;
}

// 初始化评论系统
void initCommentSystem(CommentSystem* system) {
    if (system == NULL) {
        return;
    }

    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
    system->nextId = 1;
}

// 添加主评论
int addRootComment(CommentSystem* system, CommentNode* comment) {
    if (system == NULL || comment == NULL) {
        printf("参数为空，无法添加主评论！\n");
        return 0;
    }

    // 已经是别人的回复了，不能再当作主评论加一次（否则父节点的子节点数组里留下悬空指针）
    if (comment->parent != NULL) {
        printf("该评论是其他评论的回复，不能作为主评论添加！\n");
        return 0;
    }

    // 检查是否需要扩展数组
    if (system->rootCount >= system->rootCapacity) {
        if (!growNodeArray(&system->rootComments, &system->rootCapacity)) {
            return 0;
        }
    }

    // 主评论的父指针为空、深度为 0
    comment->parent = NULL;
    comment->depth = 0;

    // 添加到主评论数组
    system->rootComments[system->rootCount] = comment;
    system->rootCount++;

    printf("主评论添加成功！\n");
    return 1;
}

/* ==================== 第四阶段：树的遍历 ==================== */

// 前序遍历：先显示当前评论，再显示子评论
void displayComment(CommentNode* node, int indent) {
    if (node == NULL) {
        return;
    }

    // 打印缩进（表示层级），每层 2 个空格
    printIndent((indent > 0) ? indent : 0);

    // 显示评论内容（作者名补齐到固定宽度，保证各列对齐）
    printf("[");
    printAuthorPadded(node->author);
    printf("] %s (点赞: %d, ID: %d)\n",
           node->content,
           node->likeCount,
           node->id);

    // 递归显示所有子评论
    for (int i = 0; i < node->childCount; i++) {
        displayComment(node->children[i], indent + 1);
    }
}

// 后序遍历：先处理子节点，再处理当前节点（用于删除等自底向上的操作）
void postOrderTraverse(CommentNode* node, void (*visit)(CommentNode*)) {
    if (node == NULL || visit == NULL) {
        return;
    }

    // 先遍历所有子节点
    for (int i = 0; i < node->childCount; i++) {
        postOrderTraverse(node->children[i], visit);
    }

    // 再处理当前节点
    visit(node);
}

// 显示所有主评论及其回复
void displayAllComments(CommentSystem* system) {
    if (system == NULL) {
        return;
    }

    if (system->rootCount == 0) {
        printf("暂无评论！\n");
        return;
    }

    printf("\n========== 评论列表 ==========\n");
    for (int i = 0; i < system->rootCount; i++) {
        printf("\n--- 主评论 %d ---\n", i + 1);
        displayComment(system->rootComments[i], 0);
    }
    printf("\n==============================\n\n");
}

/* ==================== 第五阶段：查找操作 ==================== */

// 深度优先搜索：根据ID在当前子树中查找评论，找到返回节点指针，否则返回 NULL
CommentNode* findCommentById(CommentNode* root, int id) {
    if (root == NULL) {
        return NULL;
    }

    // 当前节点匹配，直接返回
    if (root->id == id) {
        return root;
    }

    // 在子树中递归查找
    for (int i = 0; i < root->childCount; i++) {
        CommentNode* found = findCommentById(root->children[i], id);
        if (found != NULL) {
            return found;
        }
    }

    return NULL;
}

// 在整个系统（所有主评论组成的森林）中查找评论
CommentNode* findCommentInSystem(CommentSystem* system, int id) {
    if (system == NULL) {
        return NULL;
    }

    for (int i = 0; i < system->rootCount; i++) {
        CommentNode* found = findCommentById(system->rootComments[i], id);
        if (found != NULL) {
            return found;
        }
    }

    return NULL;
}

// 查找某个作者的所有评论：命中的节点写入 results，命中数量写入 count，最多 maxResults 条
void findCommentsByAuthor(CommentNode* root, const char* author,
                          CommentNode** results, int* count, int maxResults) {
    if (root == NULL || author == NULL || results == NULL || count == NULL) {
        return;
    }
    if (*count >= maxResults) {
        return;  // 结果数组已满，提前结束递归
    }

    // 当前节点匹配，加入结果数组
    if (strcmp(root->author, author) == 0) {
        results[*count] = root;
        (*count)++;
    }

    // 递归查找子树
    for (int i = 0; i < root->childCount; i++) {
        findCommentsByAuthor(root->children[i], author, results, count, maxResults);
    }
}

/* ==================== 第六阶段：删除操作 ==================== */

// 从父节点的子节点数组中移除指定子节点（只摘链，不释放内存）
void removeFromParent(CommentNode* parent, CommentNode* child) {
    if (parent == NULL || child == NULL) {
        return;
    }

    // 查找子节点在数组中的下标
    int index = -1;
    for (int i = 0; i < parent->childCount; i++) {
        if (parent->children[i] == child) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        printf("未找到子节点！\n");
        return;
    }

    // 后面的元素依次前移，填补空位
    for (int i = index; i < parent->childCount - 1; i++) {
        parent->children[i] = parent->children[i + 1];
    }

    parent->childCount--;
    child->parent = NULL;
}

// 删除评论及其所有子评论（级联删除）
void deleteComment(CommentNode* node) {
    if (node == NULL) {
        return;
    }

    // 先从后往前删除所有子评论（子节点被摘掉后 childCount 会变小，倒序遍历不会漏）
    for (int i = node->childCount - 1; i >= 0; i--) {
        deleteComment(node->children[i]);
    }

    // 再从父节点中摘除自己
    if (node->parent != NULL) {
        removeFromParent(node->parent, node);
    }

    // 释放子节点数组与节点本身
    free(node->children);
    node->children = NULL;
    free(node);
}

// 从系统中删除指定ID的评论（连同它的所有回复）
int deleteCommentFromSystem(CommentSystem* system, int id) {
    if (system == NULL) {
        return 0;
    }

    CommentNode* target = findCommentInSystem(system, id);
    if (target == NULL) {
        printf("未找到ID为 %d 的评论！\n", id);
        return 0;
    }

    // 主评论需要先从主评论数组里摘掉，否则数组里会留下野指针
    if (target->parent == NULL) {
        for (int i = 0; i < system->rootCount; i++) {
            if (system->rootComments[i] == target) {
                for (int j = i; j < system->rootCount - 1; j++) {
                    system->rootComments[j] = system->rootComments[j + 1];
                }
                system->rootCount--;
                break;
            }
        }
    }

    // 删除评论及其所有子评论
    deleteComment(target);

    printf("评论 %d 及其所有回复已删除！\n", id);
    return 1;
}

/* ==================== 第七阶段：统计和辅助功能 ==================== */

// 统计某个评论及其所有子评论的总数
int countAllComments(CommentNode* root) {
    if (root == NULL) {
        return 0;
    }

    int count = 1;  // 当前节点自己

    // 递归统计所有子节点
    for (int i = 0; i < root->childCount; i++) {
        count += countAllComments(root->children[i]);
    }

    return count;
}

// 统计系统中的总评论数（含所有层级）
int countTotalComments(CommentSystem* system) {
    if (system == NULL) {
        return 0;
    }

    int total = 0;
    for (int i = 0; i < system->rootCount; i++) {
        total += countAllComments(system->rootComments[i]);
    }
    return total;
}

// 计算树的最大深度（单节点树深度为1，空树为0）
int getTreeDepth(CommentNode* root) {
    if (root == NULL) {
        return 0;
    }
    if (root->childCount == 0) {
        return 1;
    }

    int maxChildDepth = 0;
    for (int i = 0; i < root->childCount; i++) {
        int childDepth = getTreeDepth(root->children[i]);
        if (childDepth > maxChildDepth) {
            maxChildDepth = childDepth;
        }
    }

    return 1 + maxChildDepth;
}

// 给评论点赞
void likeComment(CommentNode* comment) {
    if (comment == NULL) {
        printf("评论不存在！\n");
        return;
    }

    comment->likeCount++;
    printf("评论 %d 点赞成功！当前点赞数：%d\n", comment->id, comment->likeCount);
}

// 读取一行输入到 dest，去掉行尾的换行符（同时兼容 Windows 的 \r\n）
// 返回 1 表示读到内容，返回 0 表示输入已结束（EOF，例如管道读完或 Ctrl+D）
static int readLine(char* dest, size_t cap) {
    if (dest == NULL || cap == 0) {
        return 0;
    }

    if (fgets(dest, (int)cap, stdin) == NULL) {
        dest[0] = '\0';
        return 0;
    }

    dest[strcspn(dest, "\r\n")] = '\0';
    return 1;
}

// 输入评论信息：内容与作者
void inputCommentInfo(char* content, char* author) {
    printf("请输入评论内容：");
    readLine(content, MAX_CONTENT_LEN);

    printf("请输入作者名称：");
    readLine(author, MAX_AUTHOR_LEN);
}

/* ==================== 第八阶段：菜单系统 ==================== */

// 主菜单
void showMainMenu() {
    printf("\n========== 评论系统 ==========\n");
    printf("1. 添加主评论\n");
    printf("2. 添加回复\n");
    printf("3. 显示所有评论\n");
    printf("4. 查找评论\n");
    printf("5. 删除评论\n");
    printf("6. 点赞评论\n");
    printf("7. 统计信息\n");
    printf("0. 退出程序\n");
    printf("================================\n");
    printf("请选择操作：");
}

// 查找子菜单
void showSearchMenu() {
    printf("\n========== 查找评论 ==========\n");
    printf("1. 根据ID查找\n");
    printf("2. 根据作者查找\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
    printf("请选择操作：");
}

/* ==================== 第九阶段：主程序整合 ==================== */

// 读取一个整数选项：整行读入再解析，非数字返回 -1，避免 scanf 把非法字符留在缓冲区里死循环
// 返回 -2 表示输入流已结束（EOF）
static int readChoiceInt(void) {
    char buffer[64];
    if (!readLine(buffer, sizeof(buffer))) {
        return -2;
    }

    if (buffer[0] == '\0') {
        return -1;
    }

    char* end = NULL;
    long value = strtol(buffer, &end, 10);

    if (end == buffer) {
        return -1;  // 一个数字都没读到
    }
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (*end != '\0') {
        return -1;  // 数字后面还有多余字符，如 "1abc"
    }

    return (int)value;
}

// 释放整个评论系统的内存
static void freeCommentSystem(CommentSystem* system) {
    if (system == NULL) {
        return;
    }

    for (int i = 0; i < system->rootCount; i++) {
        deleteComment(system->rootComments[i]);
    }

    free(system->rootComments);
    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
}

int main(void) {
    // 1. 声明变量并初始化系统
    CommentSystem system;
    initCommentSystem(&system);

    int choice;
    int subChoice;
    int commentId;
    int parentId;
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];

    printf("欢迎使用评论系统！\n");

    // 2. 主循环
    while (1) {
        showMainMenu();
        choice = readChoiceInt();

        // 输入流结束（Ctrl+D / Ctrl+Z 或管道读完）：正常退出，避免空转
        if (choice == -2) {
            printf("\n输入已结束，程序退出。\n");
            freeCommentSystem(&system);
            return 0;
        }

        switch (choice) {
            case 1: {  // 添加主评论
                inputCommentInfo(content, author);
                if (content[0] == '\0') {
                    printf("评论内容不能为空！\n");
                    break;
                }
                if (author[0] == '\0') {
                    copyText(author, sizeof(author), "匿名");
                }

                CommentNode* newComment = createCommentNode(
                    system.nextId++, content, author
                );
                if (newComment != NULL) {
                    addRootComment(&system, newComment);
                }
                break;
            }

            case 2: {  // 添加回复
                printf("请输入父评论ID：");
                parentId = readChoiceInt();

                CommentNode* parent = findCommentInSystem(&system, parentId);
                if (parent == NULL) {
                    printf("未找到ID为 %d 的评论！\n", parentId);
                    break;
                }

                inputCommentInfo(content, author);
                if (content[0] == '\0') {
                    printf("回复内容不能为空！\n");
                    break;
                }
                if (author[0] == '\0') {
                    copyText(author, sizeof(author), "匿名");
                }

                CommentNode* newReply = createCommentNode(
                    system.nextId++, content, author
                );
                if (newReply != NULL) {
                    // 添加失败（如超过 3 层）时节点没挂上树，需要自己释放
                    if (!addReply(parent, newReply)) {
                        free(newReply);
                    }
                }
                break;
            }

            case 3:  // 显示所有评论
                displayAllComments(&system);
                break;

            case 4:  // 查找评论（子菜单）
                while (1) {
                    showSearchMenu();
                    subChoice = readChoiceInt();

                    if (subChoice == -2) {
                        printf("\n输入已结束，程序退出。\n");
                        freeCommentSystem(&system);
                        return 0;
                    }

                    if (subChoice == 0) {
                        break;
                    }

                    if (subChoice == 1) {  // 根据ID查找
                        printf("请输入评论ID：");
                        commentId = readChoiceInt();

                        CommentNode* found = findCommentInSystem(&system, commentId);
                        if (found != NULL) {
                            printf("\n找到评论：\n");
                            displayComment(found, 0);
                        } else {
                            printf("未找到ID为 %d 的评论！\n", commentId);
                        }
                    } else if (subChoice == 2) {  // 根据作者查找
                        printf("请输入作者名称：");
                        readLine(author, sizeof(author));

                        CommentNode* results[100];
                        int count = 0;
                        for (int i = 0; i < system.rootCount; i++) {
                            findCommentsByAuthor(
                                system.rootComments[i], author, results, &count, 100
                            );
                        }

                        if (count == 0) {
                            printf("未找到作者「%s」的评论！\n", author);
                        } else {
                            printf("\n%s 的所有评论（共 %d 条）：\n", author, count);
                            for (int j = 0; j < count; j++) {
                                displayComment(results[j], 0);
                            }
                        }
                    } else {
                        printf("无效的选择，请重新输入！\n");
                    }
                }
                break;

            case 5:  // 删除评论
                printf("请输入要删除的评论ID：");
                commentId = readChoiceInt();
                deleteCommentFromSystem(&system, commentId);
                break;

            case 6: {  // 点赞评论
                printf("请输入要点赞的评论ID：");
                commentId = readChoiceInt();

                CommentNode* target = findCommentInSystem(&system, commentId);
                if (target != NULL) {
                    likeComment(target);
                } else {
                    printf("未找到ID为 %d 的评论！\n", commentId);
                }
                break;
            }

            case 7: {  // 统计信息
                int total = countTotalComments(&system);

                printf("\n========== 统计信息 ==========\n");
                printf("主评论数量：%d\n", system.rootCount);
                printf("总评论数量：%d\n", total);
                if (system.rootCount > 0) {
                    printf("平均每主评论回复数：%.2f\n",
                           (float)(total - system.rootCount) / system.rootCount);
                    int maxDepth = 0;
                    for (int i = 0; i < system.rootCount; i++) {
                        int depth = getTreeDepth(system.rootComments[i]);
                        if (depth > maxDepth) {
                            maxDepth = depth;
                        }
                    }
                    printf("最大层级数：%d（主评论算第 1 层）\n", maxDepth);
                }
                printf("==============================\n\n");
                break;
            }

            case 0:  // 退出程序：先释放所有动态内存
                printf("感谢使用，再见！\n");
                freeCommentSystem(&system);
                return 0;

            default:
                printf("无效的选择，请重新输入！\n");
                break;
        }
    }

    return 0;
}
