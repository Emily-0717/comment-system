#include <stdio.h>   // 用于输入输出（printf, scanf, fgets等）
#include <stdlib.h>  // 用于动态内存分配（malloc, free, realloc）
#include <string.h>  // 用于字符串操作（strcpy, strcmp, strlen等）
#include <time.h>    // 用于时间戳生成（time）

#define MAX_CONTENT_LEN 512       // 评论内容最大长度
#define MAX_AUTHOR_LEN 64         // 作者名称最大长度
#define MAX_DEPTH 3               // 最大嵌套深度（抖音限制3层）
#define INIT_CHILDREN_CAPACITY 4  // 初始子节点数组容量
