/* C语言数据结构课程作业：模拟音乐播放器 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>

/* 第一阶段：定义常量，数组长度与输入长度保持一致 */
#define MAX_NAME_LEN 100
#define MAX_ARTIST_LEN 100
#define MAX_ALBUM_LEN 100

/* 第二阶段：定义数据结构 */
typedef struct {
    char name[MAX_NAME_LEN];
    char artist[MAX_ARTIST_LEN];
    char album[MAX_ALBUM_LEN];
} Song;

/* 单链表：保存歌曲列表 */
typedef struct ListNode {
    Song song;
    struct ListNode *next;
} ListNode;

/* 链式队列：从队尾入队，从队头出队 */
typedef struct QueueNode {
    Song song;
    struct QueueNode *next;
} QueueNode;

typedef struct Queue {
    QueueNode *front;
    QueueNode *rear;
    int size;
} Queue;

/* 链式栈：在栈顶入栈和出栈 */
typedef struct StackNode {
    Song song;
    struct StackNode *next;
} StackNode;

typedef struct Stack {
    StackNode *top;
    int size;
} Stack;

/* 第三阶段：链表操作 */

ListNode *createListNode(Song song)
{
    ListNode *node = (ListNode *)malloc(sizeof(ListNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    node->song = song;
    node->next = NULL;
    return node;
}

/* 按歌曲名称查找，找不到时返回 NULL */
ListNode *findSongInList(ListNode *head, const char *name)
{
    ListNode *current = head;
    if (name == NULL) {
        return NULL;
    }

    while (current != NULL) {
        if (strcmp(current->song.name, name) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

/* 尾部插入：head 的地址允许修改空链表的头指针 */
void addSongToList(ListNode **head, Song song)
{
    ListNode *node;
    ListNode *current;

    if (head == NULL || song.name[0] == '\0') {
        return;
    }
    /* 使用歌名定位歌曲，避免加入重复名称 */
    if (findSongInList(*head, song.name) != NULL) {
        printf("歌曲名称已存在，请使用其他名称！\n");
        return;
    }

    node = createListNode(song);
    if (node == NULL) {
        return;
    }
    if (*head == NULL) {
        *head = node;
    } else {
        current = *head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = node;
    }
    printf("歌曲添加成功！\n");
}

/* 删除节点，注意删除头节点与普通节点的区别 */
void deleteSongFromList(ListNode **head, const char *name)
{
    ListNode *current;
    ListNode *previous = NULL;
    if (head == NULL || name == NULL) {
        return;
    }

    current = *head;
    while (current != NULL) {
        if (strcmp(current->song.name, name) == 0) {
            if (previous == NULL) {
                *head = current->next;
            } else {
                previous->next = current->next;
            }
            free(current);
            printf("歌曲删除成功！\n");
            return;
        }
        previous = current;
        current = current->next;
    }
    printf("未找到该歌曲！\n");
}

/* 显示单首歌曲信息 */
void displaySong(Song song)
{
    printf("歌曲名称：%s\n歌手：%s\n专辑：%s\n",
           song.name, song.artist, song.album);
}

void displayAllSongs(ListNode *head)
{
    ListNode *current = head;
    int index = 1;

    if (head == NULL) {
        printf("歌曲列表为空！\n");
        return;
    }
    printf("\n========== 歌曲列表 ==========\n");
    while (current != NULL) {
        printf("%d. %s | %s | %s\n", index++,
               current->song.name, current->song.artist, current->song.album);
        current = current->next;
    }
    printf("共有 %d 首歌曲。\n", index - 1);
}

/* 可选功能：修改歌曲信息 */
void modifySongInList(ListNode *head, const char *name, Song newSong)
{
    ListNode *found = findSongInList(head, name);
    ListNode *duplicate;
    if (found == NULL) {
        printf("未找到该歌曲！\n");
        return;
    }
    if (newSong.name[0] == '\0') {
        return;
    }
    duplicate = findSongInList(head, newSong.name);
    if (duplicate != NULL && duplicate != found) {
        printf("新的歌曲名称已存在！\n");
        return;
    }
    found->song = newSong;
    printf("歌曲信息修改成功！\n");
}

/* 可选功能：冒泡排序，只交换歌曲数据，不改变链表指针 */
void sortSongsByName(ListNode **head)
{
    ListNode *current;
    ListNode *end = NULL;
    Song temp;
    int swapped;

    if (head == NULL || *head == NULL || (*head)->next == NULL) {
        printf("歌曲数量不足，无需排序！\n");
        return;
    }
    do {
        swapped = 0;
        current = *head;
        while (current->next != end) {
            if (strcmp(current->song.name, current->next->song.name) > 0) {
                temp = current->song;
                current->song = current->next->song;
                current->next->song = temp;
                swapped = 1;
            }
            current = current->next;
        }
        end = current;
    } while (swapped);
    printf("歌曲列表已按名称排序！\n");
}

/* 退出时释放整个歌曲链表 */
void clearSongList(ListNode **head)
{
    ListNode *temp;
    if (head == NULL) {
        return;
    }
    while (*head != NULL) {
        temp = *head;
        *head = (*head)->next;
        free(temp);
    }
}

/* 第四阶段：播放队列操作（先进先出） */

void initQueue(Queue *queue)
{
    if (queue != NULL) {
        queue->front = NULL;
        queue->rear = NULL;
        queue->size = 0;
    }
}

void enqueue(Queue *queue, Song song)
{
    QueueNode *node;
    if (queue == NULL || song.name[0] == '\0') {
        return;
    }
    node = (QueueNode *)malloc(sizeof(QueueNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return;
    }
    node->song = song;
    node->next = NULL;

    if (queue->rear == NULL) {
        /* 空队列：新节点同时是队头和队尾 */
        queue->front = node;
        queue->rear = node;
    } else {
        queue->rear->next = node;
        queue->rear = node;
    }
    queue->size++;
    printf("歌曲已加入播放队列！\n");
}

/* 返回1表示成功出队，返回0表示队列为空或参数错误 */
int dequeue(Queue *queue, Song *song)
{
    QueueNode *temp;
    if (queue == NULL || song == NULL || queue->front == NULL) {
        return 0;
    }

    temp = queue->front;
    *song = temp->song;
    queue->front = temp->next;
    if (queue->front == NULL) {
        /* 最后一个节点出队后，队尾也必须置空 */
        queue->rear = NULL;
    }
    queue->size--;
    free(temp);
    return 1;
}

void displayQueue(Queue *queue)
{
    QueueNode *current;
    int index = 1;
    if (queue == NULL || queue->front == NULL) {
        printf("播放队列为空！\n");
        return;
    }

    printf("\n========== 播放队列 ==========\n");
    current = queue->front;
    while (current != NULL) {
        printf("%d. %s | %s | %s\n", index++,
               current->song.name, current->song.artist, current->song.album);
        current = current->next;
    }
    printf("共有 %d 首待播放歌曲。\n", queue->size);
}

void clearQueue(Queue *queue)
{
    QueueNode *temp;
    if (queue == NULL) {
        return;
    }
    while (queue->front != NULL) {
        temp = queue->front;
        queue->front = temp->next;
        free(temp);
    }
    queue->rear = NULL;
    queue->size = 0;
}

/* 随机打乱播放队列：使用 Fisher-Yates 洗牌算法 */
void shuffleQueue(Queue *queue)
{
    Song *songs;
    Song temp;
    QueueNode *current;
    int i, j;
    if (queue == NULL || queue->size <= 1) {
        printf("播放队列为空或只有一首歌曲，无需打乱！\n");
        return;
    }

    songs = (Song *)malloc((size_t)queue->size * sizeof(Song));
    if (songs == NULL) {
        printf("内存分配失败！\n");
        return;
    }

    /* 将歌曲复制到数组，方便按照下标交换 */
    current = queue->front;
    for (i = 0; i < queue->size; i++) {
        songs[i] = current->song;
        current = current->next;
    }
    for (i = queue->size - 1; i > 0; i--) {
        j = rand() % (i + 1);
        temp = songs[i];
        songs[i] = songs[j];
        songs[j] = temp;
    }
    /* 写回原节点，保留队头、队尾与节点数量 */
    current = queue->front;
    for (i = 0; i < queue->size; i++) {
        current->song = songs[i];
        current = current->next;
    }
    free(songs);
    printf("播放队列已随机打乱！\n");
}

/* 第五阶段：播放历史栈（后进先出） */

void initStack(Stack *stack)
{
    if (stack != NULL) {
        stack->top = NULL;
        stack->size = 0;
    }
}

void push(Stack *stack, Song song)
{
    StackNode *node;
    if (stack == NULL || song.name[0] == '\0') {
        return;
    }
    node = (StackNode *)malloc(sizeof(StackNode));
    if (node == NULL) {
        printf("内存分配失败，未能记录播放历史！\n");
        return;
    }
    node->song = song;
    node->next = stack->top;
    stack->top = node;
    stack->size++;
}

int pop(Stack *stack, Song *song)
{
    StackNode *temp;
    if (stack == NULL || stack->top == NULL || song == NULL) {
        return 0;
    }
    temp = stack->top;
    *song = temp->song;
    stack->top = temp->next;
    stack->size--;
    free(temp);
    return 1;
}

/* 从栈顶开始遍历，只显示记录，不删除节点 */
void displayStack(Stack *stack)
{
    StackNode *current;
    int index = 1;
    if (stack == NULL || stack->top == NULL) {
        printf("播放历史为空！\n");
        return;
    }
    printf("\n========== 播放历史（最近播放在前） ==========\n");
    current = stack->top;
    while (current != NULL) {
        printf("%d. %s | %s | %s\n", index++,
               current->song.name, current->song.artist, current->song.album);
        current = current->next;
    }
    printf("共有 %d 条播放记录。\n", stack->size);
}

void clearStack(Stack *stack)
{
    Song temp;
    if (stack == NULL) {
        return;
    }
    while (pop(stack, &temp)) {
        /* pop 函数已经释放节点内存 */
    }
}

/* 第六阶段：辅助功能 */

/* 安全读取一行，去掉换行符；过长时丢弃多余输入 */
int readLine(char *buffer, int length)
{
    int ch;
    size_t pos;
    if (buffer == NULL || length < 2) {
        return 0;
    }
    if (fgets(buffer, length, stdin) == NULL) {
        return 0;
    }
    pos = strcspn(buffer, "\r\n");
    if (buffer[pos] != '\0') {
        buffer[pos] = '\0';
        return 1;
    }
    ch = getchar();
    if (ch == '\n' || ch == EOF) {
        return 1;
    }
    while (ch != '\n' && ch != EOF) {
        ch = getchar();
    }
    printf("输入过长，请重新输入！\n");
    return -1;
}

/* 读取不能为空的歌曲信息 */
int readText(const char *prompt, char *buffer, int length)
{
    int result;
    for (;;) {
        printf("%s", prompt);
        result = readLine(buffer, length);
        if (result == 0) {
            return 0;
        }
        if (result < 0) {
            continue;
        }
        if (buffer[0] != '\0') {
            return 1;
        }
        printf("输入不能为空，请重新输入！\n");
    }
}

/* 输入歌曲的名称、歌手和专辑 */
Song inputSong(void)
{
    Song song = {{0}, {0}, {0}};
    if (!readText("请输入歌曲名称：", song.name, MAX_NAME_LEN) ||
        !readText("请输入歌手：", song.artist, MAX_ARTIST_LEN) ||
        !readText("请输入专辑：", song.album, MAX_ALBUM_LEN)) {
        song.name[0] = '\0';
    }
    return song;
}

int getListLength(ListNode *head)
{
    int count = 0;
    while (head != NULL) {
        count++;
        head = head->next;
    }
    return count;
}

/* 随机选取歌曲链表中的一个节点，不改变歌曲列表 */
ListNode *getRandomSong(ListNode *head)
{
    int length = getListLength(head);
    int index;
    if (length == 0) {
        return NULL;
    }
    index = rand() % length;
    while (index > 0) {
        head = head->next;
        index--;
    }
    return head;
}

/* 读取菜单编号，防止输入字母导致 scanf 无限循环 */
int readChoice(void)
{
    char buffer[32];
    char *end;
    long choice;
    int result;
    for (;;) {
        printf("请选择操作：");
        result = readLine(buffer, (int)sizeof(buffer));
        if (result == 0) {
            return -1;
        }
        if (result < 0) {
            continue;
        }
        errno = 0;
        choice = strtol(buffer, &end, 10);
        if (end != buffer && errno == 0) {
            while (isspace((unsigned char)*end)) {
                end++;
            }
            if (*end == '\0' && choice >= 0 && choice <= 9) {
                return (int)choice;
            }
        }
        printf("请输入有效的菜单编号！\n");
    }
}

/* 仅模拟播放，并把播放过的歌曲压入历史栈 */
void playSong(Song song, Stack *history)
{
    printf("\n========== 正在播放 ==========\n");
    displaySong(song);
    printf("播放完成！\n");
    push(history, song);
}

/* 第七阶段：菜单系统 */

void showMainMenu(void)
{
    printf("\n========== 音乐播放器 ==========\n");
    printf("1. 歌曲管理\n");
    printf("2. 播放队列管理\n");
    printf("3. 播放历史查看\n");
    printf("4. 播放歌曲（从队列中播放）\n");
    printf("5. 随机播放（从歌曲列表中随机选择）\n");
    printf("0. 退出程序\n");
    printf("================================\n");
}

void showSongMenu(void)
{
    printf("\n========== 歌曲管理 ==========\n");
    printf("1. 添加歌曲\n");
    printf("2. 删除歌曲\n");
    printf("3. 修改歌曲\n");
    printf("4. 查询歌曲\n");
    printf("5. 显示所有歌曲\n");
    printf("6. 按名称排序\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
}

void showQueueMenu(void)
{
    printf("\n========== 播放队列管理 ==========\n");
    printf("1. 添加歌曲到播放队列\n");
    printf("2. 显示播放队列\n");
    printf("3. 清空播放队列\n");
    printf("4. 随机打乱播放队列\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
}

/* 歌曲管理子菜单：返回主菜单时直接 return */
void manageSongs(ListNode **head)
{
    int choice;
    char name[MAX_NAME_LEN];
    Song song;
    ListNode *found;

    for (;;) {
        showSongMenu();
        choice = readChoice();
        switch (choice) {
            case 1:
                song = inputSong();
                if (song.name[0] == '\0') {
                    return;
                }
                addSongToList(head, song);
                break;
            case 2:
                if (!readText("请输入要删除的歌曲名称：", name, MAX_NAME_LEN)) {
                    return;
                }
                deleteSongFromList(head, name);
                break;
            case 3:
                if (!readText("请输入要修改的歌曲名称：", name, MAX_NAME_LEN)) {
                    return;
                }
                found = findSongInList(*head, name);
                if (found == NULL) {
                    printf("未找到该歌曲！\n");
                    break;
                }
                printf("请重新输入这首歌曲的信息：\n");
                song = inputSong();
                if (song.name[0] == '\0') {
                    return;
                }
                modifySongInList(*head, name, song);
                break;
            case 4:
                if (!readText("请输入要查询的歌曲名称：", name, MAX_NAME_LEN)) {
                    return;
                }
                found = findSongInList(*head, name);
                if (found != NULL) {
                    displaySong(found->song);
                } else {
                    printf("未找到该歌曲！\n");
                }
                break;
            case 5:
                displayAllSongs(*head);
                break;
            case 6:
                sortSongsByName(head);
                break;
            case 0:
            case -1:
                return;
            default:
                printf("无效的选择，请重新输入！\n");
        }
    }
}

/* 播放队列管理子菜单 */
void manageQueue(Queue *queue, ListNode *songList)
{
    int choice;
    char name[MAX_NAME_LEN];
    ListNode *found;

    for (;;) {
        showQueueMenu();
        choice = readChoice();
        switch (choice) {
            case 1:
                if (!readText("请输入要添加到播放队列的歌曲名称：",
                              name, MAX_NAME_LEN)) {
                    return;
                }
                found = findSongInList(songList, name);
                if (found != NULL) {
                    enqueue(queue, found->song);
                } else {
                    printf("未找到该歌曲！请先在歌曲管理中添加。\n");
                }
                break;
            case 2:
                displayQueue(queue);
                break;
            case 3:
                clearQueue(queue);
                printf("播放队列已清空！\n");
                break;
            case 4:
                shuffleQueue(queue);
                break;
            case 0:
            case -1:
                return;
            default:
                printf("无效的选择，请重新输入！\n");
        }
    }
}

/* 第八阶段：主程序整合 */
int main(void)
{
    ListNode *songList = NULL;
    Queue playQueue;
    Stack playHistory;
    Song song;
    ListNode *randomSong;
    int choice;

    initQueue(&playQueue);
    initStack(&playHistory);
    srand((unsigned int)time(NULL));

    for (;;) {
        showMainMenu();
        choice = readChoice();
        switch (choice) {
            case 1:
                manageSongs(&songList);
                break;
            case 2:
                manageQueue(&playQueue, songList);
                break;
            case 3:
                displayStack(&playHistory);
                break;
            case 4:
                if (dequeue(&playQueue, &song)) {
                    playSong(song, &playHistory);
                } else {
                    printf("播放队列为空！请先添加待播放歌曲。\n");
                }
                break;
            case 5:
                randomSong = getRandomSong(songList);
                if (randomSong != NULL) {
                    playSong(randomSong->song, &playHistory);
                } else {
                    printf("歌曲列表为空！请先添加歌曲。\n");
                }
                break;
            case 0:
            case -1:
                /* 程序结束前释放所有动态分配的内存 */
                clearSongList(&songList);
                clearQueue(&playQueue);
                clearStack(&playHistory);
                printf("感谢使用，再见！\n");
                return 0;
            default:
                printf("无效的选择，请重新输入！\n");
        }
    }
}
