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
