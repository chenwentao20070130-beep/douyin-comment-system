
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

/* ==================== 宏定义 ==================== */

#define MAX_CONTENT_LEN 512
#define MAX_AUTHOR_LEN 64
#define MAX_DEPTH 3
#define INIT_CAPACITY 4

/* ==================== 数据结构 ==================== */

typedef struct CommentNode {
    int id;
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];
    time_t timestamp;
    int likeCount;

    struct CommentNode* parent;
    struct CommentNode** children;

    int childCount;
    int childCapacity;
    int depth;

} CommentNode;

typedef struct {
    CommentNode** rootComments;
    int rootCount;
    int rootCapacity;
    int nextId;

} CommentSystem;


/* ==================== 输入函数 ==================== */

int readLine(const char* prompt, char* buffer, size_t size) {
    size_t len;
    int ch;

    if (prompt != NULL) {
        printf("%s", prompt);
    }

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    len = strlen(buffer);

    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    return 1;
}


int readInt(const char* prompt, int* value) {
    char buffer[128];
    char* end;
    long number;

    if (prompt != NULL) {
        printf("%s", prompt);
    }

    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return 0;
    }

    if (strchr(buffer, '\n') == NULL) {
        int ch;

        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    errno = 0;
    number = strtol(buffer, &end, 10);

    if (end == buffer || errno == ERANGE ||
        number < INT_MIN || number > INT_MAX) {
        printf("输入无效，请输入整数！\n");
        return -1;
    }

    while (*end && isspace((unsigned char)*end)) {
        end++;
    }

    if (*end != '\0') {
        printf("输入无效，请重新输入！\n");
        return -1;
    }

    *value = (int)number;

    return 1;
}


int inputCommentInfo(char* content, char* author) {
    do {
        if (!readLine("请输入评论内容：",
                      content, MAX_CONTENT_LEN)) {
            return 0;
        }

        if (strlen(content) == 0) {
            printf("评论内容不能为空！\n");
        }

    } while (strlen(content) == 0);

    do {
        if (!readLine("请输入作者名称：",
                      author, MAX_AUTHOR_LEN)) {
            return 0;
        }

        if (strlen(author) == 0) {
            printf("作者名称不能为空！\n");
        }

    } while (strlen(author) == 0);

    return 1;
}


/* ==================== 节点创建 ==================== */

CommentNode* createCommentNode(
    int id,
    const char* content,
    const char* author
) {
    CommentNode* node;

    node = (CommentNode*)calloc(1, sizeof(CommentNode));

    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    node->id = id;

    strncpy(node->content, content, MAX_CONTENT_LEN - 1);
    node->content[MAX_CONTENT_LEN - 1] = '\0';

    strncpy(node->author, author, MAX_AUTHOR_LEN - 1);
    node->author[MAX_AUTHOR_LEN - 1] = '\0';

    node->timestamp = time(NULL);
    node->likeCount = 0;

    node->parent = NULL;
    node->children = NULL;

    node->childCount = 0;
    node->childCapacity = 0;
    node->depth = 0;

    return node;
}


/* ==================== 系统初始化 ==================== */

void initCommentSystem(CommentSystem* system) {
    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
    system->nextId = 1;
}


/* ==================== 添加主评论 ==================== */

int addRootComment(
    CommentSystem* system,
    CommentNode* comment
) {
    int newCapacity;
    CommentNode** newRoots;

    if (system->rootCount >= system->rootCapacity) {

        if (system->rootCapacity == 0) {
            newCapacity = INIT_CAPACITY;
        } else {
            if (system->rootCapacity >
                INT_MAX / 2) {
                printf("评论数量达到上限！\n");
                return 0;
            }

            newCapacity = system->rootCapacity * 2;
        }

        if (newCapacity >
            INT_MAX / (int)sizeof(CommentNode*)) {
            return 0;
        }

        newRoots = (CommentNode**)realloc(
            system->rootComments,
            newCapacity * sizeof(CommentNode*)
        );

        if (newRoots == NULL) {
            printf("内存扩展失败！\n");
            return 0;
        }

        system->rootComments = newRoots;
        system->rootCapacity = newCapacity;
    }

    comment->parent = NULL;
    comment->depth = 0;

    system->rootComments[system->rootCount] = comment;
    system->rootCount++;

    printf("主评论添加成功！ID：%d\n", comment->id);

    return 1;
}


/* ==================== 添加回复 ==================== */

int addReply(CommentNode* parent, CommentNode* reply) {
    int newCapacity;
    CommentNode** newChildren;

    if (parent == NULL || reply == NULL) {
        return 0;
    }

    if (parent->depth >= MAX_DEPTH) {
        printf("超过最大嵌套深度！\n");
        return 0;
    }

    if (parent->childCount >= parent->childCapacity) {

        if (parent->childCapacity == 0) {
            newCapacity = INIT_CAPACITY;
        } else {
            if (parent->childCapacity >
                INT_MAX / 2) {
                return 0;
            }

            newCapacity = parent->childCapacity * 2;
        }

        if (newCapacity >
            INT_MAX / (int)sizeof(CommentNode*)) {
            return 0;
        }

        newChildren = (CommentNode**)realloc(
            parent->children,
            newCapacity * sizeof(CommentNode*)
        );

        if (newChildren == NULL) {
            printf("内存扩展失败！\n");
            return 0;
        }

        parent->children = newChildren;
        parent->childCapacity = newCapacity;
    }

    parent->children[parent->childCount] = reply;

    reply->parent = parent;
    reply->depth = parent->depth + 1;

    parent->childCount++;

    printf("回复添加成功！ID：%d\n", reply->id);

    return 1;
}


/* ==================== 评论显示 ==================== */

void displayCommentLine(CommentNode* node, int indent) {
    char timeText[32];
    struct tm* timeInfo;

    if (node == NULL) {
        return;
    }

    strcpy(timeText, "未知时间");

    timeInfo = localtime(&node->timestamp);

    if (timeInfo != NULL) {
        strftime(timeText, sizeof(timeText),
                 "%Y-%m-%d %H:%M:%S", timeInfo);
    }

    printf("%*s[ID:%d] 作者：%s\n",
           indent * 2, "",
           node->id,
           node->author);

    printf("%*s内容：%s\n",
           indent * 2 + 2, "",
           node->content);

    printf("%*s点赞：%d | 时间：%s\n",
           indent * 2 + 2, "",
           node->likeCount,
           timeText);
}


/* 前序遍历 */

void displayComment(CommentNode* node, int indent) {
    int i;

    if (node == NULL) {
        return;
    }

    displayCommentLine(node, indent);

    for (i = 0; i < node->childCount; i++) {
        displayComment(node->children[i], indent + 1);
    }
}


/* 显示全部评论 */

void displayAllComments(CommentSystem* system) {
    int i;

    if (system->rootCount == 0) {
        printf("\n暂无评论！\n");
        return;
    }

    printf("\n========== 评论列表 ==========\n");

    for (i = 0; i < system->rootCount; i++) {
        printf("\n--- 主评论 %d ---\n", i + 1);
        displayComment(system->rootComments[i], 0);
    }

    printf("\n==============================\n");
}


/* ==================== 评论查找 ==================== */

CommentNode* findCommentById(CommentNode* root, int id) {
    int i;
    CommentNode* found;

    if (root == NULL) {
        return NULL;
    }

    if (root->id == id) {
        return root;
    }

    for (i = 0; i < root->childCount; i++) {

        found = findCommentById(root->children[i], id);

        if (found != NULL) {
            return found;
        }
    }

    return NULL;
}


CommentNode* findCommentInSystem(
    CommentSystem* system,
    int id
) {
    int i;
    CommentNode* found;

    for (i = 0; i < system->rootCount; i++) {

        found = findCommentById(
            system->rootComments[i], id
        );

        if (found != NULL) {
            return found;
        }
    }

    return NULL;
}


/* 根据作者查找 */

void findCommentsByAuthor(
    CommentNode* root,
    const char* author,
    CommentNode** results,
    int* count,
    int maxResults
) {
    int i;

    if (root == NULL || *count >= maxResults) {
        return;
    }

    if (strcmp(root->author, author) == 0) {
        results[*count] = root;
        (*count)++;
    }

    for (i = 0; i < root->childCount; i++) {
        findCommentsByAuthor(
            root->children[i],
            author,
            results,
            count,
            maxResults
        );
    }
}


/* ==================== 评论删除 ==================== */

void removeFromParent(
    CommentNode* parent,
    CommentNode* child
) {
    int i;
    int index;

    if (parent == NULL || child == NULL) {
        return;
    }

    index = -1;

    for (i = 0; i < parent->childCount; i++) {
        if (parent->children[i] == child) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        return;
    }

    for (i = index; i < parent->childCount - 1; i++) {
        parent->children[i] = parent->children[i + 1];
    }

    parent->childCount--;

    child->parent = NULL;
}


/* 递归级联删除 */

void deleteComment(CommentNode* node) {
    CommentNode* child;

    if (node == NULL) {
        return;
    }

    if (node->parent != NULL) {
        removeFromParent(node->parent, node);
    }

    while (node->childCount > 0) {

        child = node->children[node->childCount - 1];

        deleteComment(child);
    }

    free(node->children);
    free(node);
}


/* 从系统中删除 */

int deleteCommentFromSystem(
    CommentSystem* system,
    int id
) {
    CommentNode* target;
    int i;
    int index;

    target = findCommentInSystem(system, id);

    if (target == NULL) {
        printf("未找到ID为%d的评论！\n", id);
        return 0;
    }

    if (target->parent == NULL) {

        index = -1;

        for (i = 0; i < system->rootCount; i++) {
            if (system->rootComments[i] == target) {
                index = i;
                break;
            }
        }

        if (index != -1) {
            for (i = index; i < system->rootCount - 1; i++) {
                system->rootComments[i] =
                    system->rootComments[i + 1];
            }

            system->rootCount--;
        }
    }

    deleteComment(target);

    printf("评论及其所有回复已删除！\n");

    return 1;
}


/* ==================== 评论统计 ==================== */

int countAllComments(CommentNode* root) {
    int count;
    int i;

    if (root == NULL) {
        return 0;
    }

    count = 1;

    for (i = 0; i < root->childCount; i++) {
        count += countAllComments(root->children[i]);
    }

    return count;
}


int countTotalComments(CommentSystem* system) {
    int total;
    int i;

    total = 0;

    for (i = 0; i < system->rootCount; i++) {
        total += countAllComments(system->rootComments[i]);
    }

    return total;
}


/* 计算树的高度 */

int getTreeDepth(CommentNode* root) {
    int i;
    int maxDepth;
    int childDepth;

    if (root == NULL) {
        return 0;
    }

    maxDepth = 0;

    for (i = 0; i < root->childCount; i++) {

        childDepth = getTreeDepth(root->children[i]);

        if (childDepth > maxDepth) {
            maxDepth = childDepth;
        }
    }

    return maxDepth + 1;
}


/* 显示统计信息 */

void displayStatistics(CommentSystem* system) {
    int total;
    int replies;
    int maxDepth;
    int depth;
    int i;

    total = countTotalComments(system);
    replies = total - system->rootCount;
    maxDepth = 0;

    for (i = 0; i < system->rootCount; i++) {

        depth = getTreeDepth(system->rootComments[i]) - 1;

        if (depth > maxDepth) {
            maxDepth = depth;
        }
    }

    printf("\n========== 评论统计 ==========\n");
    printf("主评论数量：%d\n", system->rootCount);
    printf("回复数量：%d\n", replies);
    printf("评论总数：%d\n", total);
    printf("最大嵌套深度：%d\n", maxDepth);
    printf("==============================\n");
}


/* ==================== 点赞功能 ==================== */

void likeComment(CommentNode* comment) {
    if (comment == NULL) {
        printf("评论不存在！\n");
        return;
    }

    if (comment->likeCount == INT_MAX) {
        printf("点赞数已达到上限！\n");
        return;
    }

    comment->likeCount++;

    printf("点赞成功！当前点赞数：%d\n",
           comment->likeCount);
}


/* ==================== 菜单系统 ==================== */

void showMainMenu(void) {
    printf("\n");
    printf("====================================\n");
    printf("        模拟抖音评论管理系统\n");
    printf("====================================\n");
    printf("1. 添加主评论\n");
    printf("2. 添加回复\n");
    printf("3. 显示所有评论\n");
    printf("4. 查找评论\n");
    printf("5. 删除评论\n");
    printf("6. 点赞评论\n");
    printf("7. 统计信息\n");
    printf("0. 退出程序\n");
    printf("====================================\n");
    printf("请选择操作：");
}


void showSearchMenu(void) {
    printf("\n========== 查找评论 ==========\n");
    printf("1. 根据ID查找\n");
    printf("2. 根据作者查找\n");
    printf("0. 返回主菜单\n");
    printf("==============================\n");
    printf("请选择操作：");
}


/* ==================== 添加主评论操作 ==================== */

void handleAddRoot(CommentSystem* system) {
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];
    CommentNode* node;

    if (system->nextId == INT_MAX) {
        printf("评论ID已达到上限！\n");
        return;
    }

    if (!inputCommentInfo(content, author)) {
        return;
    }

    node = createCommentNode(
        system->nextId, content, author
    );

    if (node == NULL) {
        return;
    }

    if (addRootComment(system, node)) {
        system->nextId++;
    } else {
        free(node);
    }
}


/* ==================== 添加回复操作 ==================== */

void handleAddReply(CommentSystem* system) {
    int parentId;
    CommentNode* parent;
    CommentNode* reply;
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];

    if (readInt("请输入要回复的评论ID：", &parentId) != 1) {
        return;
    }

    parent = findCommentInSystem(system, parentId);

    if (parent == NULL) {
        printf("未找到该评论！\n");
        return;
    }

    if (parent->depth >= MAX_DEPTH) {
        printf("该评论已达到最大回复深度！\n");
        return;
    }

    if (system->nextId == INT_MAX) {
        printf("评论ID已达到上限！\n");
        return;
    }

    if (!inputCommentInfo(content, author)) {
        return;
    }

    reply = createCommentNode(
        system->nextId, content, author
    );

    if (reply == NULL) {
        return;
    }

    if (addReply(parent, reply)) {
        system->nextId++;
    } else {
        free(reply);
    }
}


/* ==================== 查找操作 ==================== */

void handleSearch(CommentSystem* system) {
    int choice;
    int status;
    int id;
    int total;
    int count;
    int i;

    char author[MAX_AUTHOR_LEN];

    CommentNode* found;
    CommentNode** results;

    while (1) {

        showSearchMenu();

        status = readInt(NULL, &choice);

        if (status == 0) {
            return;
        }

        if (status < 0) {
            continue;
        }

        if (choice == 0) {
            return;
        }

        if (choice == 1) {

            if (readInt("请输入评论ID：", &id) != 1) {
                continue;
            }

            found = findCommentInSystem(system, id);

            if (found != NULL) {
                printf("\n找到评论：\n");
                displayCommentLine(found, 0);
            } else {
                printf("未找到该评论！\n");
            }

        } else if (choice == 2) {

            if (!readLine("请输入作者名称：",
                          author, MAX_AUTHOR_LEN)) {
                return;
            }

            total = countTotalComments(system);

            if (total == 0) {
                printf("当前没有评论！\n");
                continue;
            }

            results = (CommentNode**)malloc(
                total * sizeof(CommentNode*)
            );

            if (results == NULL) {
                printf("内存分配失败！\n");
                continue;
            }

            count = 0;

            for (i = 0; i < system->rootCount; i++) {

                findCommentsByAuthor(
                    system->rootComments[i],
                    author,
                    results,
                    &count,
                    total
                );
            }

            if (count == 0) {
                printf("没有找到该作者的评论！\n");
            } else {
                printf("\n找到%d条评论：\n", count);

                for (i = 0; i < count; i++) {
                    displayCommentLine(results[i], 0);
                }
            }

            free(results);

        } else {

            printf("无效选项！\n");
        }
    }
}


/* ==================== 删除操作 ==================== */

void handleDelete(CommentSystem* system) {
    int id;
    int confirm;
    CommentNode* target;

    if (readInt("请输入要删除的评论ID：", &id) != 1) {
        return;
    }

    target = findCommentInSystem(system, id);

    if (target == NULL) {
        printf("未找到该评论！\n");
        return;
    }

    printf("\n即将删除以下评论及其全部回复：\n");

    displayCommentLine(target, 0);

    if (readInt("确认删除？(1=确认，0=取消)：",
                &confirm) != 1) {
        return;
    }

    if (confirm == 1) {
        deleteCommentFromSystem(system, id);
    } else {
        printf("已取消删除！\n");
    }
}


/* ==================== 点赞操作 ==================== */

void handleLike(CommentSystem* system) {
    int id;
    CommentNode* target;

    if (readInt("请输入要点赞的评论ID：", &id) != 1) {
        return;
    }

    target = findCommentInSystem(system, id);

    likeComment(target);
}


/* ==================== 内存释放 ==================== */

void freeCommentTree(CommentNode* root) {
    int i;

    if (root == NULL) {
        return;
    }

    for (i = 0; i < root->childCount; i++) {
        freeCommentTree(root->children[i]);
    }

    free(root->children);
    free(root);
}


void freeCommentSystem(CommentSystem* system) {
    int i;

    for (i = 0; i < system->rootCount; i++) {
        freeCommentTree(system->rootComments[i]);
    }

    free(system->rootComments);

    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
}


/* ==================== 主函数 ==================== */

int main(void) {
    CommentSystem system;
    int choice;
    int status;

    initCommentSystem(&system);

    printf("\n");
    printf("====================================\n");
    printf("      欢迎使用模拟抖音评论系统\n");
    printf("====================================\n");

    while (1) {

        showMainMenu();

        status = readInt(NULL, &choice);

        if (status == 0) {
            break;
        }

        if (status < 0) {
            continue;
        }

        switch (choice) {

            case 1:
                handleAddRoot(&system);
                break;

            case 2:
                handleAddReply(&system);
                break;

            case 3:
                displayAllComments(&system);
                break;

            case 4:
                handleSearch(&system);
                break;

            case 5:
                handleDelete(&system);
                break;

            case 6:
                handleLike(&system);
                break;

            case 7:
                displayStatistics(&system);
                break;

            case 0:
                printf("\n正在退出系统...\n");
                freeCommentSystem(&system);
                printf("内存释放成功！\n");
                printf("感谢使用，再见！\n");
                return 0;

            default:
                printf("无效选项，请重新输入！\n");
                break;
        }
    }

    freeCommentSystem(&system);

    printf("\n程序已安全退出！\n");

    return 0;
}
