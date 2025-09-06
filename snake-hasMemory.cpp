#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <climits>
#include <ctime>
#include <random>
#include <cstdio>

using namespace std;
const int my_snake_id = 2024201560;
const int MAXTICK = 256;
// 游戏实体定义
struct SnakeHead{
    int id;
    int score;
    int y;
    int x;
};
struct Item {
    int y;
    int x;
    int value;
    int lifetime;
};

struct Snake {
    int id;
    int length;
    int score;
    int direction;
    int shield_cd;
    int shield_time;
    vector<pair<int, int>> body; // 身体坐标，从头部到尾部
};

struct Chest {
    int y;
    int x;
    int score;
};

struct Key {
    int y;
    int x;
    int holder_id;
    int remaining_time;
};

struct SafeZone {
    int current_min_y;
    int current_min_x;
    int current_max_y;
    int current_max_x;
    int next_tick;
    int next_min_y;
    int next_min_x;
    int next_max_y;
    int next_max_x;
    int final_tick;
    int final_min_y;
    int final_min_x;
    int final_max_y;
    int final_max_x;
};

// 游戏状态
struct GameState {
    int remaining_ticks;
    vector<Item> items;
    vector<Snake> snakes;
    vector<Chest> chests;
    vector<Key> keys;
    SafeZone safe_zone;
    string memory;
    vector<SnakeHead> last_snake_heads;
    vector<SnakeHead> death_conversions;
    int last_snakes;
    int last_conversions;
};

// 方向常量
const int LEFT = 0;
const int UP = 1;
const int RIGHT = 2;
const int DOWN = 3;
const int ACTIVATE_SHIELD = 4;

// 解析输入数据
GameState parseInput() {
    GameState state;
    string line;
    
    // 读取剩余游戏刻
    getline(cin, line);
    state.remaining_ticks = stoi(line);
    
    // 读取物品总数
    getline(cin, line);
    int item_count = stoi(line);
    
    // 读取物品信息
    for (int i = 0; i < item_count; i++) {
        getline(cin, line);
        istringstream iss(line);
        Item item;
        iss >> item.y >> item.x >> item.value >> item.lifetime;
        state.items.push_back(item);
    }
    
    // 读取蛇的数量
    getline(cin, line);
    int snake_count = stoi(line);
    
    // 读取每条蛇的信息
    for (int i = 0; i < snake_count; i++) {
        // 读取蛇的基本信息
        getline(cin, line);
        istringstream iss(line);
        Snake snake;
        iss >> snake.id >> snake.length >> snake.score >> snake.direction 
            >> snake.shield_cd >> snake.shield_time;
        
        // 读取蛇的身体坐标
        for (int j = 0; j < snake.length; j++) {
            getline(cin, line);
            istringstream iss_body(line);
            int y, x;
            iss_body >> y >> x;
            snake.body.push_back({y, x});
        }
        
        state.snakes.push_back(snake);
    }
    
    // 读取宝箱数量
    getline(cin, line);
    int chest_count = stoi(line);
    
    // 读取宝箱信息
    for (int i = 0; i < chest_count; i++) {
        getline(cin, line);
        istringstream iss(line);
        Chest chest;
        iss >> chest.y >> chest.x >> chest.score;
        state.chests.push_back(chest);
    }
    
    // 读取钥匙数量
    getline(cin, line);
    int key_count = stoi(line);
    
    // 读取钥匙信息
    for (int i = 0; i < key_count; i++) {
        getline(cin, line);
        istringstream iss(line);
        Key key;
        iss >> key.y >> key.x >> key.holder_id >> key.remaining_time;
        state.keys.push_back(key);
    }
    
    // 读取安全区信息 - 第一行
    getline(cin, line);
    istringstream iss_safe1(line);
    iss_safe1 >> state.safe_zone.current_min_x >> state.safe_zone.current_min_y 
              >> state.safe_zone.current_max_x >> state.safe_zone.current_max_y;
    
    // 读取安全区信息 - 第二行
    getline(cin, line);
    istringstream iss_safe2(line);
    iss_safe2 >> state.safe_zone.next_tick >> state.safe_zone.next_min_x 
              >> state.safe_zone.next_min_y >> state.safe_zone.next_max_x 
              >> state.safe_zone.next_max_y;
    
    // 读取安全区信息 - 第三行
    getline(cin, line);
    istringstream iss_safe3(line);
    iss_safe3 >> state.safe_zone.final_tick >> state.safe_zone.final_min_x 
              >> state.safe_zone.final_min_y >> state.safe_zone.final_max_x 
              >> state.safe_zone.final_max_y;
    
    // 检查是否有Memory数据
    if (state.remaining_ticks < MAXTICK){
        cin >> state.last_snakes;
        for(int i=0; i<state.last_snakes; i++){
            SnakeHead sh;
            cin >> sh.id >> sh.score >> sh.y >> sh.x;
            state.last_snake_heads.push_back(sh);
        }
        cin >> state.last_conversions;
        for(int i=0; i < state.last_conversions; i++){
            SnakeHead sh;
            cin >> sh.id >> sh.score >> sh.y >> sh.x;
            state.death_conversions.push_back(sh);
        }
    }
    return state;
}

bool isInFutureSafeZone(const GameState& state, int y, int x);
// 1.检查有无蛇死亡，若有，则找出哪条蛇死了；2.检查有无死亡转化被吃掉
void checkSnakeHeads(GameState& state){
    for(auto it = state.death_conversions.begin(); it != state.death_conversions.end(); ){
        bool erased = false;
        for(const auto& snake : state.snakes){
            if(snake.body[0].first == it->y && snake.body[0].second == it->x){
                it = state.death_conversions.erase(it);
                erased = true;
                break;
            }
        }
        if(!isInFutureSafeZone(state,it->y,it->x)){
            it = state.death_conversions.erase(it);
            erased = true;
        }
        if(!erased){
            ++it;
        }
    }
    if(state.last_snake_heads.size() == state.snakes.size())return;
    else{
        for(const auto& lastsnake : state.last_snake_heads){
            SnakeHead sh;
            sh = lastsnake;
            bool if_alive=false;
            for(const auto& nowsnake : state.snakes){
                if(lastsnake.id == nowsnake.id){
                    if_alive = true;
                    break;
                }
            }
            if(!if_alive&&sh.score>0){
                state.death_conversions.push_back(sh);
            }
        }
    }
}

// 输出memory
void printMemory(const GameState& state){
    cout<<state.snakes.size()<<" ";
    for(int i=0;i<state.snakes.size();i++){
        cout<<state.snakes[i].id<<" "<<state.snakes[i].score<<" "<<state.snakes[i].body[0].first<<" "<<state.snakes[i].body[0].second<<" ";
    }
    cout<<state.death_conversions.size()<<" ";
    for(int i=0;i<state.death_conversions.size();i++){
        cout<<state.death_conversions[i].id<<" "<<state.death_conversions[i].score<<" "<<state.death_conversions[i].y<<" "<<state.death_conversions[i].x<<" ";
    }
}
// 计算两点之间的曼哈顿距离
int manhattanDistance(int x1, int y1, int x2, int y2) {
    return abs(x1 - x2) + abs(y1 - y2);
}

// 检查是否不在其他蛇头周围一格内
bool isNotNearOtherSnakeHead(const GameState& state, int y, int x) {
    for (const auto& snake : state.snakes) {
        if (snake.id == my_snake_id) continue; // 跳过自己
        
        int head_y = snake.body[0].first;
        int head_x = snake.body[0].second;
        
        // 检查是否在蛇头周围一格内
        if (manhattanDistance(x, y, head_x, head_y) <= 1) {
            return false;
        }
    }
    return true;
}

// 检查是否在当前安全区内
bool isInCurrentSafeZone(const GameState& state, int y, int x) {
    return (y >= state.safe_zone.current_min_y && 
            y <= state.safe_zone.current_max_y &&
            x >= state.safe_zone.current_min_x && 
            x <= state.safe_zone.current_max_x);
}

// 检查是否在未来的安全区内（考虑安全区收缩）
bool isInFutureSafeZone(const GameState& state, int y, int x) {
    int current_tick = 256 - state.remaining_ticks;
    
    // 如果已经达到最终收缩阶段，使用最终安全区
    if (state.safe_zone.final_tick != -1 && current_tick >= state.safe_zone.final_tick) {
        return (y >= state.safe_zone.final_min_y && 
                y <= state.safe_zone.final_max_y &&
                x >= state.safe_zone.final_min_x && 
                x <= state.safe_zone.final_max_x);
    }
    
    // 如果已经达到下一次收缩阶段，使用下一次安全区
    if (state.safe_zone.next_tick != -1 && current_tick >= state.safe_zone.next_tick-1) {
        return (y >= state.safe_zone.next_min_y && 
                y <= state.safe_zone.next_max_y &&
                x >= state.safe_zone.next_min_x && 
                x <= state.safe_zone.next_max_x);
    }
    
    // 否则使用当前安全区
    return isInCurrentSafeZone(state, y, x);
}


// 检查是否不在其他蛇身上（除了自己）
bool isNotOnOtherSnakeBody(const GameState& state, int y, int x) {
    for (const auto& snake : state.snakes) {
        if (snake.id == my_snake_id) continue; // 跳过自己
        
        for (const auto& body_part : snake.body) {
            if (body_part.first == y && body_part.second == x) {
                return false;
            }
        }
    }
    return true;
}

// 检查是不是在地图内
bool isInWalls(int y, int x) {
    return (y>=0 && y<30 && x>=0 && x<40);
}

// 检查是否不在障碍物上（陷阱和无钥匙宝箱）
bool isNotOnObstacle(const GameState& state, int y, int x) {
    //检查陷阱
    for (const auto& item : state.items) {
        if (item.value == -2 && item.y == y && item.x == x) {
            return false;
        }
    }
    //检查无钥匙宝箱
    bool has_key = false;
    for (const auto& key : state.keys) {
        if (key.holder_id == my_snake_id) {
            has_key = true;
            break;
        }
    }
    
    if (!has_key) {
        for (const auto& chest : state.chests) {
            if (chest.y == y && chest.x == x) {
                return false;
            }
        }
    }
    return true;
}

// 检查位置是否安全（不在障碍物、其他蛇身体上，且在安全区内）
bool isPositionSafe(const GameState& state, int y, int x, bool shield) {
    // 检查是否在安全区内
    if (!isInFutureSafeZone(state, y, x)) {
        if(!shield)
        return false;
    }
    // 检查是否在地图内
    if(!isInWalls(y,x)){
        return false;
    }
    // 检查是否在其他蛇的身体上（除了自己）
    if(!isNotOnOtherSnakeBody(state, y, x)) {
        if(!shield)
        return false;
    }
    // 检查是否在另一条蛇头一格内
    if (!isNotNearOtherSnakeHead(state, y, x)) {
        if(!shield)
        return false;
    }
    // 检查是否在陷阱上
    if(!isNotOnObstacle(state, y, x)) {
        return false;
    }
    
    return true;
}

// 决策函数
int makeDecision(const GameState& state) {
    // 找到自己的蛇
    Snake my_snake;
    bool has_shield=false;
    for (const auto& snake : state.snakes) {
        if (snake.id == my_snake_id) {
            my_snake = snake;
            break;
        }
    }
    if(my_snake.shield_time-1>0)has_shield=true;
    // 获取蛇头位置
    int head_y = my_snake.body[0].first;
    int head_x = my_snake.body[0].second;
    bool has_key = false, exists_key=false;
    /* // 如果有护盾且冷却结束，考虑激活护盾
    if (my_snake.shield_cd == 0 && my_snake.score >= 20) {
        // 检查是否在危险位置（靠近边界或其他蛇）
        bool in_danger = false;
        
        // 检查是否靠近边界
        if (head_y <= state.safe_zone.current_min_y + 2 || 
            head_y >= state.safe_zone.current_max_y - 2 ||
            head_x <= state.safe_zone.current_min_x + 2 || 
            head_x >= state.safe_zone.current_max_x - 2) {
            in_danger = true;
        }
        
        // 检查附近是否有其他蛇
        for (const auto& snake : state.snakes) {
            if (snake.id == my_snake_id) continue;
            
            int other_head_y = snake.body[0].first;
            int other_head_x = snake.body[0].second;
            
            if (manhattanDistance(head_x, head_y, other_head_x, other_head_y) <= 3) {
                in_danger = true;
                break;
            }
        }
        
    } */
    
    // 评估四个方向的移动
    vector<pair<int, int>> directions = {
        {LEFT, 0},   // 左: (y, x-1)
        {UP, 0},     // 上: (y-1, x)
        {RIGHT, 0},  // 右: (y, x+1)
        {DOWN, 0}    // 下: (y+1, x)
    };

    // 检查我们是否持有钥匙
    for(int i=0; i<state.keys.size(); i++){
        if(state.keys[i].holder_id == my_snake_id){
            has_key = true;
            break;
        }
    }
    // 检查我们是否有未被拾取的钥匙
    for(int i=0; i<state.keys.size(); i++){
        if(state.keys[i].holder_id == -1&&isInFutureSafeZone(state, state.keys[i].y, state.keys[i].x)){
            exists_key = true;
            break;
        }
    }
    // 对四个象限评分
   for (int i = 0; i < 4; i++) {
        int new_y = head_y, new_x = head_x;
        switch (directions[i].first) {
            case LEFT: new_x--; break;
            case UP: new_y--; break;
            case RIGHT: new_x++; break;
            case DOWN: new_y++; break;
        }
        
        // 基本安全评估
        if (!isPositionSafe(state, new_y, new_x, has_shield)||(directions[i].first == LEFT && my_snake.direction == RIGHT) ||
            (directions[i].first == RIGHT && my_snake.direction == LEFT) ||
            (directions[i].first == UP && my_snake.direction == DOWN) ||
            (directions[i].first == DOWN && my_snake.direction == UP)) {
            directions[i].second = -1000000000; // 非常低的分数
            if(!isNotNearOtherSnakeHead(state, new_y, new_x)&&!((directions[i].first == LEFT && my_snake.direction == RIGHT) ||
            (directions[i].first == RIGHT && my_snake.direction == LEFT) ||
            (directions[i].first == UP && my_snake.direction == DOWN) ||
            (directions[i].first == DOWN && my_snake.direction == UP)))directions[i].second+=5000000;
            int current_tick=256-state.remaining_ticks;
            if(state.safe_zone.next_tick != -1 && current_tick >= state.safe_zone.next_tick&&new_y<=state.safe_zone.next_max_y&&new_y>=state.safe_zone.next_min_y
            &&new_x<=state.safe_zone.next_max_x&&new_x>=state.safe_zone.next_min_x){
                directions[i].second+=5000000;
            }
            continue;
        }
        if(new_y>state.safe_zone.final_max_y||new_y<state.safe_zone.final_min_y
            ||new_x>state.safe_zone.final_max_x||new_x<state.safe_zone.final_min_x){
                directions[i].second-=5000;
            }
        // 评估该方向对应的象限内的资源价值
        int quadrant_score = 0;
        int search_radius = 5; // 搜索半径
        
        // 定义象限范围
        int min_y, max_y, min_x, max_x;
        
        switch (directions[i].first) {
            case LEFT:
                min_x = head_x - search_radius;
                max_x = head_x - 1;
                min_y = head_y - search_radius;
                max_y = head_y + search_radius;
                break;
            case RIGHT:
                min_x = head_x + 1;
                max_x = head_x + search_radius;
                min_y = head_y - search_radius;
                max_y = head_y + search_radius;
                break;
            case UP:
                min_x = head_x - search_radius;
                max_x = head_x + search_radius;
                min_y = head_y - search_radius;
                max_y = head_y - 1;
                break;
            case DOWN:
                min_x = head_x - search_radius;
                max_x = head_x + search_radius;
                min_y = head_y + 1;
                max_y = head_y + search_radius;
                break;
        }
        
        // 确保不超出地图边界
        min_x = max(min_x, 0);
        max_x = min(max_x, 39); // 地图宽度40，x从0到39
        min_y = max(min_y, 0);
        max_y = min(max_y, 29); // 地图高度30，y从0到29
        
        // 搜索该象限内的物品
        for (int i=0;i<state.items.size();i++) {
            if (state.items[i].y >= min_y && state.items[i].y <= max_y && state.items[i].x >= min_x && state.items[i].x <= max_x) {
                
                if (state.items[i].value > 0) { // 普通食物
                    quadrant_score += state.items[i].value * 800;
                } else if (state.items[i].value == -1) { // 增长豆
                    quadrant_score += 300 ;
                } else if (state.items[i].value == -2) { // 陷阱
                    quadrant_score -= 200 ;
                }
            }
        }
        
        // 搜索象限内的死亡转化
        for(int i=0; i<state.death_conversions.size();i++){
            if (state.death_conversions[i].y >= min_y && state.death_conversions[i].y <= max_y && state.death_conversions[i].x >= min_x && state.death_conversions[i].x <= max_x){
                quadrant_score += state.death_conversions[i].score * 75;
            }
        }
        /* // 搜索该象限内的钥匙（如果我们还没有钥匙）
        if (exists_key&&!has_key) {
            for (const auto& key : state.keys) {
                if (key.holder_id == -1 && key.y >= min_y && key.y <= max_y && 
                    key.x >= min_x && key.x <= max_x) {
                    quadrant_score += 2500; // 钥匙有高优先级
                }
            }
        }
        
        // 搜索该象限内的宝箱（如果我们有钥匙）
        if (has_key) {
            for (const auto& chest : state.chests) {
                if (chest.y >= min_y && chest.y <= max_y && chest.x >= min_x && chest.x <= max_x) {
                    int distance = manhattanDistance(head_x, head_y, chest.x, chest.y);
                    float distance_factor = 1.0 / (distance + 1);
                    quadrant_score += chest.score * 8 * distance_factor; // 宝箱有很高优先级
                }
            }
        } */
        // 检查一部内是否有死亡转化
        for(int i=0; i<state.death_conversions.size();i++){
            if(state.death_conversions[i].y == new_y && state.death_conversions[i].x == new_x){
                quadrant_score += state.death_conversions[i].score*20000;
            }
        }

        // 检查一步内是否有物品（给予更高优先级）
        for (const auto& item : state.items) {
            if (item.y == new_y && item.x == new_x) {
                if (item.value > 0) { // 普通食物
                    quadrant_score += item.value * 50000; // 一步内的食物有更高优先级
                } else if (item.value == -1) { // 增长豆
                    quadrant_score += 20000; // 一步内的增长豆有更高优先级
                }
            }
        }
        
        /* // 检查一步内是否有钥匙（如果我们还没有钥匙）
        if (!has_key) {
            for (const auto& key : state.keys) {
                if (key.holder_id == -1 && key.y == new_y && key.x == new_x) {
                    quadrant_score += 10000; // 一步内的钥匙有最高优先级
                }
            }
        }
        
        // 检查一步内是否有宝箱（如果我们有钥匙）
        if (has_key) {
            for (const auto& chest : state.chests) {
                if (chest.y == new_y && chest.x == new_x) {
                    quadrant_score += chest.score * 1500; // 一步内的宝箱有最高优先级
                }
            }
        } */
        
        // 搜索半径3内其他蛇的格数，进行减分
        int snake_penalty = 0;
        int danger_radius = 3; // 危险半径
        

        for (const auto& snake : state.snakes) {
            if (snake.id == my_snake_id) continue; // 跳过自己
            
            // 检查蛇头
            int head_distance = manhattanDistance(new_x, new_y, snake.body[0].second, snake.body[0].first);
            if (head_distance <= danger_radius) {
                snake_penalty += 100 * (danger_radius - head_distance + 1); // 距离越近惩罚越高
            }
            
            // 检查蛇身
            for (const auto& body_part : snake.body) {
                int body_distance = manhattanDistance(new_x, new_y, body_part.second, body_part.first);
                if (body_distance <= danger_radius) {
                    snake_penalty += 75 * (danger_radius - body_distance + 1); // 距离越近惩罚越高
                }
            }
        }
        switch (directions[i].first) {
            case LEFT:
                min_x = head_x - danger_radius;
                max_x = head_x - 1;
                min_y = head_y - danger_radius;
                max_y = head_y + danger_radius;
                break;
            case RIGHT:
                min_x = head_x + 1;
                max_x = head_x + danger_radius;
                min_y = head_y - danger_radius;
                max_y = head_y + danger_radius;
                break;
            case UP:
                min_x = head_x - danger_radius;
                max_x = head_x + danger_radius;
                min_y = head_y - danger_radius;
                max_y = head_y - 1;
                break;
            case DOWN:
                min_x = head_x - danger_radius;
                max_x = head_x + danger_radius;
                min_y = head_y + 1;
                max_y = head_y + danger_radius;
                break;
        }
        int bodycount=0;
        bool silu=false;
        for (const auto& snake : state.snakes) {
            for(const auto& body:snake.body){
                if(body.first>=min_y&&body.first<=max_y&&body.second>=min_x&&body.second<=max_x){
                    bodycount++;
                    if(bodycount>=7){
                        silu=true;
                        break;
                    }
                }
            }
            if(silu)break;
        }
        if(silu){
            directions[i].second=-100000000;
            continue;
        }
        
        
        // 确保不超出地图边界
        min_x = max(min_x, 0);
        max_x = min(max_x, 39); // 地图宽度40，x从0到39
        min_y = max(min_y, 0);
        max_y = min(max_y, 29); // 地图高度30，y从0到29

        quadrant_score -= snake_penalty;
        directions[i].second += quadrant_score;
        
        int centerFact;
        if(state.remaining_ticks<=36)centerFact = 500;
        else if(state.remaining_ticks <=76)centerFact = 300;
        else if(state.remaining_ticks <= 156)centerFact = 100;
        else if(state.remaining_ticks <= 176) centerFact = 50;
        else centerFact = 30;
        // 检查这个方向是否靠近安全区中心（更安全）
        int center_y = (state.safe_zone.current_min_y + state.safe_zone.current_max_y) / 2;
        int center_x = (state.safe_zone.current_min_x + state.safe_zone.current_max_x) / 2;
        int distance_to_center = manhattanDistance(new_x, new_y, center_x, center_y);
        directions[i].second += (20 - distance_to_center)*centerFact; // 越靠近中心分数越高
        
        
        
        // 鼓励探索新区域，避免在原地转圈
        // 检查这个方向是否会导致与自己的身体重合（除了尾部）
        bool will_collide_with_self = false;
        for (int j = 1; j < my_snake.body.size() - 1; j++) { // 跳过头部和尾部
            if (my_snake.body[j].first == new_y && my_snake.body[j].second == new_x) {
                will_collide_with_self = true;
                break;
            }
        }
        
        if (will_collide_with_self) {
            if (state.snakes.size() > 10) {
                directions[i].second -= 100; // 蛇多时放宽限制
            } 
            else if(my_snake.length>=10){
                directions[i].second -= 10;
            }
            else {
                directions[i].second -= 1500; // 蛇少时保持严格限制
            }
            
        }
    }
        
    //找到最近的宝箱
    if (has_key && !state.chests.empty()) {
        // 检查是否有一步可到的死亡转化
        for (int i = 0; i < 4; i++) {
            int new_y = head_y, new_x = head_x;
            
            switch (i) {
                case LEFT: new_x--; break;
                case UP: new_y--; break;
                case RIGHT: new_x++; break;
                case DOWN: new_y++; break;
            }
            
            if (!isPositionSafe(state, new_y, new_x, has_shield)) {
                continue;
            }
            for(const auto& death : state.death_conversions){
                if(death.y == new_y && death.x == new_x){
                    return i;
                }
            }
        }
        
        // 找到最近的宝箱
        Chest nearest_chest;
        int min_chest_distance = INT_MAX;
        for (const auto& chest : state.chests) {
            int distance = manhattanDistance(head_x, head_y, chest.x, chest.y);
            if (distance < min_chest_distance) {
                min_chest_distance = distance;
                nearest_chest = chest;
            }
        }
        
        // 计算宝箱与蛇头的x和y差值
        int dx = nearest_chest.x - head_x;
        int dy = nearest_chest.y - head_y;
    
        // 确定横向和纵向的优先方向
        int horizontal_dir = (dx > 0) ? RIGHT : LEFT;
        int vertical_dir = (dy > 0) ? DOWN : UP;
    
        // 检查这两个方向是否安全
        bool horizontal_safe = false;
        bool vertical_safe = false;
    
        int h_y = head_y, h_x = head_x;
        int v_y = head_y, v_x = head_x;
    
        switch (horizontal_dir) {
            case LEFT: h_x--; break;
            case RIGHT: h_x++; break;
        }
    
        switch (vertical_dir) {
            case UP: v_y--; break;
            case DOWN: v_y++; break;
        }
    
        horizontal_safe = !(!isPositionSafe(state, h_y, h_x, has_shield)||(horizontal_dir == LEFT && my_snake.direction == RIGHT) ||
                (horizontal_dir == RIGHT && my_snake.direction == LEFT));
        vertical_safe = !(!isPositionSafe(state, v_y, v_x, has_shield)||(vertical_dir == UP && my_snake.direction == DOWN) ||
                (vertical_dir == DOWN && my_snake.direction == UP));
    
            // 如果两个方向都安全，选择分数较高的方向
            if (horizontal_safe && vertical_safe) {
                int horizontal_score = 0;
                int vertical_score = 0;
        
            // 获取这两个方向的分数
            for (const auto& dir : directions) {
                if (dir.first == horizontal_dir) {
                    horizontal_score = dir.second;
                } else if (dir.first == vertical_dir) {
                    vertical_score = dir.second;
                }
            }
        
            return (horizontal_score >= vertical_score) ? horizontal_dir : vertical_dir;
        }
        // 如果只有一个方向安全，选择安全的方向
        else if (horizontal_safe) {
            return horizontal_dir;
        }
        else if (vertical_safe) {
            return vertical_dir;
        }
        // 如果两个方向都不安全，则选择所有方向中得分最高的安全方向
        else {
            int best_score = INT_MIN;
            int best_dir = my_snake.direction;
        
            for (const auto& dir : directions) {
                if (dir.second > best_score) {
                    int new_y = head_y, new_x = head_x;
                
                    switch (dir.first) {
                        case LEFT: new_x--; break;
                        case UP: new_y--; break;
                        case RIGHT: new_x++; break;
                        case DOWN: new_y++; break;
                    }
                
                    if (!(!isPositionSafe(state, new_y, new_x, has_shield)||(dir.first == LEFT && my_snake.direction == RIGHT) ||
            (dir.first == RIGHT && my_snake.direction == LEFT) ||
            (dir.first == UP && my_snake.direction == DOWN) ||
            (dir.first == DOWN && my_snake.direction == UP))) {
                        best_score = dir.second;
                        best_dir = dir.first;
                    }
                }
            }
            if(best_score == INT16_MIN){
                for(const auto& dir: directions){
                    int new_y = head_y, new_x = head_x;
                    switch (dir.first) {
                        case LEFT: new_x--; break;
                        case UP: new_y--; break;
                        case RIGHT: new_x++; break;
                        case DOWN: new_y++; break;
                    }
                    if((!isNotNearOtherSnakeHead(state, new_y, new_x))&&!((dir.first == LEFT && my_snake.direction == RIGHT) ||
                    (dir.first == RIGHT && my_snake.direction == LEFT) ||
                    (dir.first == UP && my_snake.direction == DOWN) ||
                    (dir.first == DOWN && my_snake.direction == UP)))
                        return dir.first;
                }
            }
            
            return best_dir;
        }
    }
    // 找到最近的钥匙
    if (exists_key&&!has_key) {
        Key nearest_key;
        int min_key_distance = INT_MAX;
        for (const auto& key : state.keys) {
            if(key.holder_id != -1)continue;
            int distance = manhattanDistance(head_x, head_y, key.x, key.y);
            if (distance < min_key_distance) {
                min_key_distance = distance;
                nearest_key = key;
            }
        }
        
        // 计算宝箱与蛇头的x和y差值
        int dx = nearest_key.x - head_x;
        int dy = nearest_key.y - head_y;
        
        // 确定横向和纵向的优先方向
        int horizontal_dir = (dx > 0) ? RIGHT : LEFT;
        int vertical_dir = (dy > 0) ? DOWN : UP;
        
        // 检查这两个方向是否安全
        bool horizontal_safe = false;
        bool vertical_safe = false;
        
        int h_y = head_y, h_x = head_x;
        int v_y = head_y, v_x = head_x;
        
        switch (horizontal_dir) {
            case LEFT: h_x--; break;
            case RIGHT: h_x++; break;
        }
        
        switch (vertical_dir) {
            case UP: v_y--; break;
            case DOWN: v_y++; break;
        }
        
        horizontal_safe = !(!isPositionSafe(state, h_y, h_x, has_shield)||(horizontal_dir == LEFT && my_snake.direction == RIGHT) ||
                (horizontal_dir == RIGHT && my_snake.direction == LEFT));
        vertical_safe = !(!isPositionSafe(state, v_y, v_x, has_shield)||(vertical_dir == UP && my_snake.direction == DOWN) ||
                (vertical_dir == DOWN && my_snake.direction == UP));
        
        // 检查是否有一步内可以吃到的食物/增长豆
        bool has_immediate_food = false;
        int immediate_food_dir = -1;
        int immediate_food_score = 0;
        
        for (int i = 0; i < 4; i++) {
            int new_y = head_y, new_x = head_x;
            
            switch (i) {
                case LEFT: new_x--; break;
                case UP: new_y--; break;
                case RIGHT: new_x++; break;
                case DOWN: new_y++; break;
            }
            
            if (!isPositionSafe(state, new_y, new_x, has_shield)) {
                continue;
            }
            if (!has_key) {
                for (const auto& key : state.keys) {
                    if (key.holder_id == -1 && key.y == new_y && key.x == new_x) {
                        return i;
                    }
                }
            }
            // 检查一步内是否有食物
            for (const auto& item : state.items) {
                if (item.y == new_y && item.x == new_x) {
                    if (item.value > 0) { // 普通食物
                        int score = item.value * 25;
                        if (score > immediate_food_score) {
                            immediate_food_score = score;
                            immediate_food_dir = i;
                            has_immediate_food = true;
                        }
                    } else if (item.value == -1) { // 增长豆
                        int score = 70;
                        if (score > immediate_food_score) {
                            immediate_food_score = score;
                            immediate_food_dir = i;
                            has_immediate_food = true;
                        }
                    }
                }
            }
            // 若一步可到死亡转化立即选择该方向
            for(const auto& death : state.death_conversions){
                if(death.y == new_y && death.x == new_x){
                    return i;
                }
            }
        }
    
        // 如果有一步内可以吃到的食物/增长豆，优先选择该方向
        if (has_immediate_food) {
            return immediate_food_dir;
        }
        
        // 如果两个方向都安全，选择分数较高的方向
        if (horizontal_safe && vertical_safe) {
            int horizontal_score = 0;
            int vertical_score = 0;
            
            // 获取这两个方向的分数
            for (const auto& dir : directions) {
                if (dir.first == horizontal_dir) {
                    horizontal_score = dir.second;
                } else if (dir.first == vertical_dir) {
                    vertical_score = dir.second;
                }
            }
            
            return (horizontal_score >= vertical_score) ? horizontal_dir : vertical_dir;
        }
        // 如果只有一个方向安全，选择安全的方向
        else if (horizontal_safe) {
            return horizontal_dir;
        }
        else if (vertical_safe) {
            return vertical_dir;
        }
        // 如果两个方向都不安全，则选择所有方向中得分最高的安全方向
        else {
            int best_direction;
            int highest_score = INT_MIN;
            vector<int> max_dirs;
            
            
            // 如果得分有最高的方向则选择它，没有或有多个最高分则随机选择
            for (const auto& dir : directions) {
                if (dir.second > highest_score) {
                    highest_score = dir.second;
                    best_direction = dir.first;
                    max_dirs.clear();
                    max_dirs.push_back(dir.first);
                    continue;
                }
                if(dir.second == highest_score){
                    max_dirs.push_back(dir.first);
                }
            }
            if(max_dirs.size() > 1){
            int random = rand()%max_dirs.size();
            
            // 生成随机数
            best_direction = max_dirs[random];
            }
            return best_direction;
        }
    }
    // 选择得分最高的方向
    int best_direction;
    int highest_score = INT_MIN;
    vector<int> max_dirs;
    
    
    // 如果得分有最高的方向则选择它，没有或有多个最高分则随机选择
    for (const auto& dir : directions) {
        if (dir.second > highest_score) {
            highest_score = dir.second;
            best_direction = dir.first;
            max_dirs.clear();
            max_dirs.push_back(dir.first);
            continue;
        }
        if(dir.second == highest_score){
            max_dirs.push_back(dir.first);
        }
    }
    if(max_dirs.size() > 1){
    int random = rand()%max_dirs.size();
    
    // 生成随机数
    best_direction = max_dirs[random];
    }
    return best_direction;
}

int main() {
    srand(time(0)); // 使用当前时间作为种子
    // 解析输入
    GameState state = parseInput();

    checkSnakeHeads(state);
    // 做出决策


    int decision = makeDecision(state);
    
    // 输出决策
    cout << decision << endl;
    printMemory(state);
    // 可以输出一些记忆信息（可选）
    // cout << decision << endl;
    // cout << "SOME_MEMORY_DATA" << endl;
    
    return 0;
}