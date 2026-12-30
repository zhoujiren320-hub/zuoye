/* 数据结构课程作业2：使用多叉树（森林）实现简易评论系统。 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <errno.h>
#include <ctype.h>

#define MAX_CONTENT_LEN 512
#define MAX_AUTHOR_LEN 64
#define MAX_DEPTH 3
#define INIT_CHILDREN_CAPACITY 4

/* 主评论的深度为0，最多允许三层回复。 */
typedef struct CommentNode {
    int id;
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];
    time_t timestamp;
    int likeCount;
    struct CommentNode *parent;
    struct CommentNode **children;
    int childCount;
    int childCapacity;
    int depth;
} CommentNode;

/* 所有主评论共同组成森林，每棵树的根节点是一条主评论。 */
typedef struct {
    CommentNode **rootComments;
    int rootCount;
    int rootCapacity;
    int nextId;
} CommentSystem;

/* 第三阶段：创建节点、建立父子关系和初始化系统。 */
CommentNode *createCommentNode(int id, const char *content, const char *author) {
    CommentNode *node;
    if (id <= 0 || content == NULL || author == NULL ||
        content[0] == '\0' || author[0] == '\0' ||
        strlen(content) >= MAX_CONTENT_LEN || strlen(author) >= MAX_AUTHOR_LEN) {
        return NULL;
    }
    node = (CommentNode *)malloc(sizeof(CommentNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }
    node->id = id;
    strcpy(node->content, content);
    strcpy(node->author, author);
    node->timestamp = time(NULL);
    node->likeCount = 0;
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;
    node->depth = 0;
    return node;
}

void initCommentSystem(CommentSystem *system) {
    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
    system->nextId = 1;
}

/* 主评论数组和子评论数组共用扩容方法；失败时保留原指针。 */
static int expandArray(CommentNode ***array, int *capacity, int count) {
    int newCapacity;
    CommentNode **newArray;
    if (count < *capacity) {
        return 1;
    }
    if (*capacity > INT_MAX / 2) {
        printf("评论数量已达到容量限制！\n");
        return 0;
    }
    newCapacity = *capacity == 0 ? INIT_CHILDREN_CAPACITY : *capacity * 2;
    if ((size_t)newCapacity > (size_t)-1 / sizeof(CommentNode *)) {
        return 0;
    }
    newArray = (CommentNode **)realloc(*array,
                                      (size_t)newCapacity * sizeof(CommentNode *));
    if (newArray == NULL) {
        printf("内存分配失败，评论未添加！\n");
        return 0;
    }
    *array = newArray;
    *capacity = newCapacity;
    return 1;
}

int addRootComment(CommentSystem *system, CommentNode *node) {
    if (node == NULL || node->parent != NULL) {
        return 0;
    }
    if (!expandArray(&system->rootComments, &system->rootCapacity,
                     system->rootCount)) {
        return 0;
    }
    node->depth = 0;
    system->rootComments[system->rootCount++] = node;
    return 1;
}

int addReply(CommentNode *parent, CommentNode *reply) {
    if (parent == NULL || reply == NULL || reply == parent || reply->parent != NULL) {
        return 0;
    }
    if (parent->depth >= MAX_DEPTH) {
        printf("超过最大嵌套深度（%d层回复）！无法添加回复。\n", MAX_DEPTH);
        return 0;
    }
    if (!expandArray(&parent->children, &parent->childCapacity, parent->childCount)) {
        return 0;
    }
    reply->parent = parent;
    reply->depth = parent->depth + 1;
    parent->children[parent->childCount++] = reply;
    return 1;
}

/* 第四阶段：前序遍历显示，后序遍历释放内存。 */
static void displayOneComment(const CommentNode *node, int indent) {
    char date[32] = "未知时间";
    struct tm *local = localtime(&node->timestamp);
    int i;
    if (local != NULL) {
        strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", local);
    }
    for (i = 0; i < indent; i++) {
        printf("    ");
    }
    if (indent > 0) {
        printf("|-- ");
    }
    printf("[ID:%d] %s: %s  (点赞:%d | %s)\n",
           node->id, node->author, node->content, node->likeCount, date);
}

void displayComment(const CommentNode *node, int indent) {
    int i;
    if (node == NULL) {
        return;
    }
    displayOneComment(node, indent);
    for (i = 0; i < node->childCount; i++) {
        displayComment(node->children[i], indent + 1);
    }
}

void postOrderTraverse(CommentNode *node) {
    int i;
    if (node == NULL) {
        return;
    }
    /* 先释放所有孩子，再释放子节点指针数组和自己。 */
    for (i = 0; i < node->childCount; i++) {
        postOrderTraverse(node->children[i]);
    }
    free(node->children);
    free(node);
}

void displayAllComments(const CommentSystem *system) {
    int i;
    if (system->rootCount == 0) {
        printf("暂无评论！\n");
        return;
    }
    printf("\n========== 全部评论 ==========\n");
    for (i = 0; i < system->rootCount; i++) {
        displayComment(system->rootComments[i], 0);
    }
}

/* 第五阶段：对评论树进行深度优先查找。 */
CommentNode *findCommentById(CommentNode *node, int id) {
    int i;
    CommentNode *found;
    if (node == NULL || node->id == id) {
        return node;
    }
    for (i = 0; i < node->childCount; i++) {
        found = findCommentById(node->children[i], id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

CommentNode *findCommentInSystem(const CommentSystem *system, int id) {
    int i;
    CommentNode *found;
    for (i = 0; i < system->rootCount; i++) {
        found = findCommentById(system->rootComments[i], id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

/* 按作者精确匹配，遍历整个子树；返回匹配条数。 */
int findCommentsByAuthor(const CommentNode *node, const char *author) {
    int i, count = 0;
    if (node == NULL) {
        return 0;
    }
    if (strcmp(node->author, author) == 0) {
        displayOneComment(node, node->depth);
        count++;
    }
    for (i = 0; i < node->childCount; i++) {
        count += findCommentsByAuthor(node->children[i], author);
    }
    return count;
}

/* 第六阶段：先断开父子联系，再级联删除。 */
int removeFromParent(CommentNode *node) {
    int i, j;
    CommentNode *parent = node->parent;
    if (parent == NULL) {
        return 0;
    }
    for (i = 0; i < parent->childCount; i++) {
        if (parent->children[i] == node) {
            for (j = i; j < parent->childCount - 1; j++) {
                parent->children[j] = parent->children[j + 1];
            }
            parent->children[--parent->childCount] = NULL;
            node->parent = NULL;
            return 1;
        }
    }
    return 0;
}

void deleteComment(CommentNode *node) {
    if (node != NULL && (node->parent == NULL || removeFromParent(node))) {
        postOrderTraverse(node);
    }
}

int deleteCommentFromSystem(CommentSystem *system, int id) {
    int i, j;
    CommentNode *node = findCommentInSystem(system, id);
    if (node == NULL) {
        return 0;
    }
    if (node->parent == NULL) {
        /* 根节点没有父节点，应从系统的主评论数组中移除。 */
        for (i = 0; i < system->rootCount; i++) {
            if (system->rootComments[i] == node) {
                for (j = i; j < system->rootCount - 1; j++) {
                    system->rootComments[j] = system->rootComments[j + 1];
                }
                system->rootComments[--system->rootCount] = NULL;
                deleteComment(node);
                return 1;
            }
        }
        return 0;
    }
    deleteComment(node);
    return 1;
}

void freeCommentSystem(CommentSystem *system) {
    int i;
    for (i = 0; i < system->rootCount; i++) {
        postOrderTraverse(system->rootComments[i]);
    }
    free(system->rootComments);
    initCommentSystem(system);
}

/* 第七阶段：递归统计节点个数、树高以及辅助功能。 */
int countAllComments(const CommentNode *node) {
    int i, total = 1;
    if (node == NULL) {
        return 0;
    }
    for (i = 0; i < node->childCount; i++) {
        total += countAllComments(node->children[i]);
    }
    return total;
}

int countTotalComments(const CommentSystem *system) {
    int i, total = 0;
    for (i = 0; i < system->rootCount; i++) {
        total += countAllComments(system->rootComments[i]);
    }
    return total;
}

/* 树高按节点层数计算：空树0，只有根节点的树1。 */
int getTreeDepth(const CommentNode *node) {
    int i, height = 0, childHeight;
    if (node == NULL) {
        return 0;
    }
    for (i = 0; i < node->childCount; i++) {
        childHeight = getTreeDepth(node->children[i]);
        if (childHeight > height) {
            height = childHeight;
        }
    }
    return height + 1;
}

void likeComment(CommentNode *node) {
    if (node != NULL && node->likeCount < INT_MAX) {
        node->likeCount++;
        printf("点赞成功！当前点赞数：%d\n", node->likeCount);
    }
}

static void showStatistics(const CommentSystem *system) {
    int i, height, maxHeight = 0;
    int total = countTotalComments(system);
    int replies = total - system->rootCount;
    for (i = 0; i < system->rootCount; i++) {
        height = getTreeDepth(system->rootComments[i]);
        if (height > maxHeight) {
            maxHeight = height;
        }
    }
    printf("\n========== 统计信息 ==========\n");
    printf("评论总数：%d\n主评论数量：%d\n回复总数：%d\n",
           total, system->rootCount, replies);
    printf("平均回复数：%.2f\n", system->rootCount == 0 ? 0.0 :
           (double)replies / system->rootCount);
    printf("最大树高：%d（包含主评论）\n", maxHeight);
    printf("最大回复深度：%d\n", maxHeight > 0 ? maxHeight - 1 : 0);
}

/* 读取一整行，检测超长输入，避免剩余字符干扰下一次输入。 */
static int readLine(const char *prompt, char *buffer, int capacity) {
    int ch;
    size_t len;
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buffer, capacity, stdin) == NULL) {
            return 0;
        }
        len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[--len] = '\0';
        } else {
            ch = getchar();
            if (ch != '\n' && ch != EOF) {
                while ((ch = getchar()) != '\n' && ch != EOF) {
                    /* 清除这一行余下的字符。 */
                }
                printf("输入过长，请重新输入！\n");
                continue;
            }
        }
        if (len > 0 && buffer[len - 1] == '\r') {
            buffer[--len] = '\0';
        }
        if (buffer[strspn(buffer, " \t\r\n")] == '\0') {
            printf("输入不能为空，请重新输入！\n");
            continue;
        }
        return 1;
    }
}

int inputCommentInfo(char *content, char *author) {
    return readLine("请输入评论内容：", content, MAX_CONTENT_LEN) &&
           readLine("请输入作者名称：", author, MAX_AUTHOR_LEN);
}

static int readInt(const char *prompt, int *value) {
    char line[64];
    char *end;
    long number;
    while (readLine(prompt, line, (int)sizeof(line))) {
        errno = 0;
        number = strtol(line, &end, 10);
        if (end != line) {
            while (isspace((unsigned char)*end)) {
                end++;
            }
            if (*end == '\0' && errno != ERANGE && number >= 0 && number <= INT_MAX) {
                *value = (int)number;
                return 1;
            }
        }
        printf("请输入有效的非负整数！\n");
    }
    return 0;
}

/* 第八阶段：主菜单与查找子菜单。 */
void showMainMenu(void) {
    printf("\n========== 评论系统 ==========\n"
           "1. 添加主评论\n2. 添加回复\n3. 显示所有评论\n"
           "4. 查找评论\n5. 删除评论\n6. 点赞评论\n7. 统计信息\n"
           "0. 退出程序\n================================\n");
}

void showSearchMenu(void) {
    printf("\n========== 查找评论 ==========\n"
           "1. 根据ID查找\n2. 根据作者查找\n0. 返回主菜单\n"
           "================================\n");
}

static int searchComments(const CommentSystem *system) {
    int choice, id, i, count;
    char author[MAX_AUTHOR_LEN];
    CommentNode *node;
    for (;;) {
        showSearchMenu();
        if (!readInt("请选择操作：", &choice)) {
            return 0;
        }
        if (choice == 0) {
            return 1;
        } else if (choice == 1) {
            if (!readInt("请输入评论ID：", &id)) {
                return 0;
            }
            node = findCommentInSystem(system, id);
            if (node == NULL) {
                printf("未找到该评论！\n");
            } else {
                printf("查找成功：\n");
                displayComment(node, 0);
            }
        } else if (choice == 2) {
            if (!readLine("请输入作者名称：", author, MAX_AUTHOR_LEN)) {
                return 0;
            }
            count = 0;
            for (i = 0; i < system->rootCount; i++) {
                count += findCommentsByAuthor(system->rootComments[i], author);
            }
            printf("共找到 %d 条评论。\n", count);
        } else {
            printf("无效选项，请重新选择！\n");
        }
    }
}

/* 第九阶段：整合菜单、输入、树操作，以及统一的退出清理。 */
int main(void) {
    CommentSystem system;
    CommentNode *parent, *node;
    char content[MAX_CONTENT_LEN], author[MAX_AUTHOR_LEN];
    int choice, id, running = 1;
    initCommentSystem(&system);

    while (running) {
        showMainMenu();
        if (!readInt("请选择操作：", &choice)) {
            break;
        }
        switch (choice) {
            case 1:
            case 2:
                parent = NULL;
                if (choice == 2) {
                    if (!readInt("请输入父评论ID：", &id)) {
                        running = 0;
                        break;
                    }
                    parent = findCommentInSystem(&system, id);
                    if (parent == NULL) {
                        printf("未找到父评论！\n");
                        break;
                    }
                    if (parent->depth >= MAX_DEPTH) {
                        printf("超过最大嵌套深度（%d层回复）！无法添加回复。\n", MAX_DEPTH);
                        break;
                    }
                }
                if (system.nextId == INT_MAX) {
                    printf("评论ID已达到限制！\n");
                    break;
                }
                if (!inputCommentInfo(content, author)) {
                    running = 0;
                    break;
                }
                node = createCommentNode(system.nextId, content, author);
                if (node == NULL) {
                    break;
                }
                if ((choice == 1 && addRootComment(&system, node)) ||
                    (choice == 2 && addReply(parent, node))) {
                    printf("%s添加成功！评论ID：%d\n",
                           choice == 1 ? "主评论" : "回复", system.nextId++);
                } else {
                    /* 若添加失败，节点还未归入森林，由此处负责释放。 */
                    deleteComment(node);
                }
                break;
            case 3:
                displayAllComments(&system);
                break;
            case 4:
                running = searchComments(&system);
                break;
            case 5:
                if (!readInt("请输入要删除的评论ID：", &id)) {
                    running = 0;
                    break;
                }
                if (deleteCommentFromSystem(&system, id)) {
                    printf("删除成功！该评论及全部回复已删除。\n");
                } else {
                    printf("未找到该评论！\n");
                }
                break;
            case 6:
                if (!readInt("请输入要点赞的评论ID：", &id)) {
                    running = 0;
                    break;
                }
                node = findCommentInSystem(&system, id);
                if (node == NULL) {
                    printf("未找到该评论！\n");
                } else {
                    likeComment(node);
                }
                break;
            case 7:
                showStatistics(&system);
                break;
            case 0:
                running = 0;
                break;
            default:
                printf("无效选项，请重新选择！\n");
        }
    }
    freeCommentSystem(&system);
    printf("已释放所有评论内存，程序退出。\n");
    return 0;
}
