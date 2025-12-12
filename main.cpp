#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- 常量定义 ---
#define MAX_SIZE 50
#define MAX_PATH_LEN (MAX_SIZE * MAX_SIZE)
#define UNVISITED -1

// --- 修正：将 Point 结构体定义提前到所有使用它的地方之前 ---

// 坐标点结构体
typedef struct {
    int r; // 行 (row)
    int c; // 列 (column)
} Point;

// --- 全局变量 ---

int M, N; // 地图的行数和列数
int K;    // 机器人的最大电量步数

// 存储原始地图
char original_map[MAX_SIZE][MAX_SIZE]; 

// 用于 BFS 搜索和路径追溯的数组
// 修正后：现在 Point 已经被定义，不会报错
Point parent[MAX_SIZE][MAX_SIZE]; // 记录父节点
int distance[MAX_SIZE][MAX_SIZE]; // 记录距离 (步数)


// --- 数据结构定义 (Queue 依赖 Point) ---

// 队列结构体 (用于 BFS)
typedef struct {
    Point data[MAX_PATH_LEN]; // 存储队列元素
    int head; // 队首索引
    int rear; // 队尾索引
} Queue;


// --- 队列操作实现 ---

void initQueue(Queue *q) {
    q->head = 0;
    q->rear = 0;
}

int isQueueEmpty(const Queue *q) {
    return q->head == q->rear;
}

void enqueue(Queue *q, Point p) {
    if (q->rear < MAX_PATH_LEN) {
        q->data[q->rear++] = p;
    } 
    // 理论上不会溢出，因为 MAX_PATH_LEN = MAX_SIZE*MAX_SIZE
}

Point dequeue(Queue *q) {
    if (!isQueueEmpty(q)) {
        return q->data[q->head++];
    }
    // 返回一个默认值，表示错误或队列为空，实际项目中应避免此情况
    Point empty = {-1, -1};
    return empty;
}

// --- 路径追溯和反转 ---

/**
 * @brief 从 target 追溯路径到 start，并反转为 start -> target 顺序。
 * @param start 起点
 * @param target 目标点
 * @param path_storage 用于存储路径的数组
 * @param path_len 存储路径长度（包含 S 和 T）
 */
void reconstructAndReversePath(Point start, Point target, Point path_storage[], int *path_len) {
    *path_len = 0;
    Point current = target;
    
    // 1. 从 target 开始，逆向存储路径 (target -> ... -> start)
    // 检查条件：current 不等于 start
    while (current.r != start.r || current.c != start.c) {
        path_storage[(*path_len)++] = current;
        
        // 移动到父节点
        current = parent[current.r][current.c];
    }
    // 加入起点 S
    path_storage[(*path_len)++] = start;
    
    // 2. 反转路径 (让顺序变为 start -> ... -> target)
    int i, j;
    Point temp;
    for (i = 0, j = *path_len - 1; i < j; i++, j--) {
        temp = path_storage[i];
        path_storage[i] = path_storage[j];
        path_storage[j] = temp;
    }
}

// --- 核心算法：BFS 搜索 ---

/**
 * @brief 使用 BFS 查找从 start 到 target 的最短路径。
 * @param start 起点
 * @param target 目标点
 * @return 最短步数，如果不可达则返回 -1。
 */
int BFS(Point start, Point target) {
    // 1. 初始化
    Queue q;
    initQueue(&q);
    
    // 重置 distance 和 parent 数组 (必须在每次 BFS 前重置)
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            distance[i][j] = UNVISITED; 
            parent[i][j] = (Point){-1, -1}; // 父节点初始化为无效坐标
        }
    }
    
    // 2. 起点处理
    enqueue(&q, start);
    distance[start.r][start.c] = 0;
    
    // 四个方向的移动增量：上，下，左，右
    int dr[] = {-1, 1, 0, 0}; 
    int dc[] = {0, 0, -1, 1}; 
    
    // 3. 搜索循环
    while (!isQueueEmpty(&q)) {
        Point current = dequeue(&q);
        
        // 检查是否到达目标点
        if (current.r == target.r && current.c == target.c) {
            return distance[current.r][current.c]; // 返回最短步数
        }
        
        // 遍历四个邻居
        for (int i = 0; i < 4; i++) {
            int next_r = current.r + dr[i];
            int next_c = current.c + dc[i];
            
            // 检查边界
            if (next_r < 0 || next_r >= M || next_c < 0 || next_c >= N) {
                continue;
            }
            
            // 检查是否是障碍物 '1'
            if (original_map[next_r][next_c] == '1') {
                continue;
            }
            
            // 检查是否已访问
            if (distance[next_r][next_c] == UNVISITED) {
                Point next_point = {next_r, next_c};
                
                // 记录父节点
                parent[next_r][next_c] = current; 
                
                // 记录步数
                distance[next_r][next_c] = distance[current.r][current.c] + 1;
                
                // 入队
                enqueue(&q, next_point);
            }
        }
    }
    
    return UNVISITED; // 未找到路径
}

// --- 可视化输出函数 ---

/**
 * @brief 打印带有路径标记的可视化地图。
 */
void printVisualizedPath(
    Point path_ST[], int len_ST, 
    Point path_TE[], int len_TE
) {
    // 创建地图副本
    char visual_map[MAX_SIZE][MAX_SIZE];
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            visual_map[i][j] = original_map[i][j];
        }
    }

    // 1. 标记 S -> T 路径 (使用 '.')
    // 排除起点 S (path_ST[0]) 和货物点 T (path_ST[len_ST - 1])
    for (int i = 1; i < len_ST - 1; i++) {
        int r = path_ST[i].r;
        int c = path_ST[i].c;
        visual_map[r][c] = '.';
    }
    
    // 2. 标记 T -> E 路径 (使用 '*')
    // 排除货物点 T (path_TE[0]) 和终点 E (path_TE[len_TE - 1])
    for (int i = 1; i < len_TE - 1; i++) {
        int r = path_TE[i].r;
        int c = path_TE[i].c;
        // 如果路径点被 '.' 覆盖，用 '*' 覆盖它
        visual_map[r][c] = '*';
    }
    
    // 3. 打印地图
    printf("\n可 视 化 路 径:\n");
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            printf("%c", visual_map[i][j]);
        }
        printf("\n");
    }
}


// --- 主函数 ---

int main() {
    Point S, T, E; // 起点、货物点、终点
    
    // 1. 输入 M, N, K
    if (scanf("%d %d %d", &M, &N, &K) != 3) return 1;

    // 2. 输入地图，并记录 S, T, E 的坐标
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            // 使用 scanf 读取单个字符
            if (scanf(" %c", &original_map[i][j]) != 1) return 1; 
            
            if (original_map[i][j] == 'S') S = (Point){i, j};
            else if (original_map[i][j] == 'T') T = (Point){i, j};
            else if (original_map[i][j] == 'E') E = (Point){i, j};
        }
    }

    // --- 3. 第一阶段搜索：S -> T ---
    int len_ST_step = BFS(S, T);

    if (len_ST_step == UNVISITED) {
        printf("无解\n");
        return 0;
    }
    
    // 存储 S -> T 的完整路径（包含 S, T）
    Point path_ST[MAX_PATH_LEN];
    int len_ST_full; 
    reconstructAndReversePath(S, T, path_ST, &len_ST_full);

    // --- 4. 第二阶段搜索：T -> E ---
    int len_TE_step = BFS(T, E); 

    if (len_TE_step == UNVISITED) {
        printf("无解\n");
        return 0;
    }
    
    // 存储 T -> E 的完整路径（包含 T, E）
    Point path_TE[MAX_PATH_LEN];
    int len_TE_full;
    reconstructAndReversePath(T, E, path_TE, &len_TE_full);

    // --- 5. 电量检查 ---
    int total_len = len_ST_step + len_TE_step;
    if (total_len > K) {
        printf("电量不足\n");
        return 0;
    }

    // --- 6. 路径输出 ---
    
    // 输出完整的坐标序列 (S -> T -> E)
    // 从 S 开始
    printf("(%d, %d)", path_ST[0].r, path_ST[0].c); 

    // 输出 S -> T 路径，跳过第一个点 S
    for (int i = 1; i < len_ST_full; i++) {
        printf(" -> (%d, %d)", path_ST[i].r, path_ST[i].c);
    }

    // 输出 T -> E 路径，跳过第一个点 T (因为 T 已经在 path_ST 路径的末尾输出过了)
    for (int i = 1; i < len_TE_full; i++) { 
        printf(" -> (%d, %d)", path_TE[i].r, path_TE[i].c);
    }
    printf("\n总步数: %d\n", total_len);
    printf("状 态: 任 务 完 成\n");

    // --- 7. 可视化输出 ---
    printVisualizedPath(path_ST, len_ST_full, path_TE, len_TE_full);

    return 0;
}