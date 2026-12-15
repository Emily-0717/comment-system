#include <stdio.h>   // 用于输入输出（printf, scanf, fgets等）
#include <stdlib.h>  // 用于动态内存分配（malloc, free, realloc）
#include <string.h>  // 用于字符串操作（strcpy, strcmp, strlen等）
#include <time.h>    // 用于时间戳生成（time）

#define MAX_CONTENT_LEN 512       // 评论内容最大长度
#define MAX_AUTHOR_LEN 64         // 作者名称最大长度
#define MAX_DEPTH 3               // 最大嵌套深度（抖音限制3层）
#define INIT_CHILDREN_CAPACITY 4  // 初始子节点数组容量

// 评论节点结构体（多叉树节点）
typedef struct CommentNode {
    int id;                        // 评论ID（唯一标识）
    char content[MAX_CONTENT_LEN]; // 评论内容
    char author[MAX_AUTHOR_LEN];   // 作者名称
    time_t timestamp;              // 时间戳
    int likeCount;                 // 点赞数

    // 树结构部分
    struct CommentNode* parent;     // 父节点指针（NULL表示主评论）
    struct CommentNode** children;   // 子节点数组（动态分配）

    int childCount;                // 当前子节点数量
    int childCapacity;              // 子节点数组容量
    int depth;                     // 嵌套深度（0表示主评论）
} CommentNode;

// 评论系统结构体（管理所有评论）
typedef struct {
    CommentNode** rootComments;  // 主评论数组（森林）
    int rootCount;               // 主评论数量
    int rootCapacity;            // 主评论数组容量
    int nextId;                  // 下一个可用的评论ID
} CommentSystem;

// 扩展节点指针数组的容量（容量不足时按 2 倍增长）。成功返回1，失败返回0
int growCommentArray(CommentNode*** array, int* capacity) {
    int newCapacity = (*capacity == 0) ? INIT_CHILDREN_CAPACITY : (*capacity) * 2;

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

// 创建新的评论节点
CommentNode* createCommentNode(int id, const char* content, const char* author) {
    CommentNode* node = (CommentNode*)malloc(sizeof(CommentNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    // 初始化基本字段（用 snprintf 限长拷贝，避免内容超长时越界）
    node->id = id;
    snprintf(node->content, sizeof(node->content), "%s", content);
    snprintf(node->author, sizeof(node->author), "%s", author);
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

    // 检查深度限制
    if (parent->depth >= MAX_DEPTH) {
        printf("超过最大嵌套深度（%d层）！无法添加回复。\n", MAX_DEPTH);
        return 0;
    }

    // 检查是否需要扩展数组
    if (parent->childCount >= parent->childCapacity) {
        if (!growCommentArray(&parent->children, &parent->childCapacity)) {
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

    // 检查是否需要扩展数组
    if (system->rootCount >= system->rootCapacity) {
        if (!growCommentArray(&system->rootComments, &system->rootCapacity)) {
            return 0;
        }
    }

    // 确保是主评论
    comment->parent = NULL;
    comment->depth = 0;

    // 添加到主评论数组
    system->rootComments[system->rootCount] = comment;
    system->rootCount++;

    printf("主评论添加成功！\n");
    return 1;
}
