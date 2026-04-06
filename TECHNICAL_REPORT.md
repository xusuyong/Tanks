# Tanks (Battle City) 技术架构分析报告

## 1. 项目概述

**Tanks** 是一个使用 C++11 和 SDL2 实现的经典 Battle City / Tank 1990 游戏。项目采用模块化架构，将引擎（渲染、音频、事件）与游戏逻辑分离。

---

## 2. 整体架构

```
┌─────────────────────────────────────────────────────────────┐
│                         App (main.cpp)                       │
│                    主循环入口，管理状态机                      │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                      StateMachine                            │
│              状态机管理 (menu → game → scores)               │
└─────────────────────────────────────────────────────────────┘
                              │
        ┌─────────────────────┼─────────────────────┐
        ▼                     ▼                     ▼
┌──────────────┐    ┌──────────────┐    ┌──────────────┐
│    Menu      │    │    Game      │    │   Scores    │
│  菜单状态     │    │   游戏状态   │    │  分数状态    │
└──────────────┘    └──────────────┘    └──────────────┘
                              │
                              ▼
                   ┌──────────────────┐
                   │StageEnvironment │
                   │   关卡环境      │
                   │ (地图、砖块、老鹰)│
                   └──────────────────┘
                              │
        ┌─────────────────────┼─────────────────────┐
        ▼                     ▼                     ▼
┌──────────────┐    ┌──────────────┐    ┌──────────────┐
│    Tank      │    │    Bullet    │    │    Bonus    │
│     坦克      │    │     子弹     │    │    道具     │
└──────────────┘    └──────────────┘    └──────────────┘
        │
        ▼
┌──────────────┐    ┌──────────────┐
│   Player     │    │    Enemy     │
│   玩家       │    │    敌人      │
└──────────────┘    └──────────────┘
```

---

## 3. 核心模块

### 3.1 引擎层 (`src/engine/`)

#### 3.1.1 渲染系统

| 文件 | 职责 |
|------|------|
| `engine.h` | 引擎接口定义，包含 `UpdateState`、`ProcessingResult` |
| `renderer.h` | 渲染器抽象基类 |
| `sdl/sdl_renderer.h` | SDL2 具体实现 |

**渲染流程**:
```
Renderer (接口)
    │
    ▼
SDLRenderer (实现)
    ├── loadTexture()     - 加载纹理集
    ├── clear()           - 清屏
    ├── drawObject()      - 绘制游戏对象
    ├── drawText()        - 绘制文字
    └── flush()           - 提交渲染
```

#### 3.1.2 事件系统

| 文件 | 职责 |
|------|------|
| `data/event.h` | 事件类型定义 (`Event`, `KeyboardEvent`, `WindowEvent`) |
| `data/keycode.h` | 按键码定义 |
| `sdl/sdl_event_mapper.h` | SDL 事件转换为引擎事件 |

**按键映射**:
```
SDL_SCANCODE_XXX  ──mapSDLEventToEngineEvent──>  KeyCode::KEY_XXX
```

#### 3.1.3 音频系统

| 文件 | 职责 |
|------|------|
| `sound_manager.h` | 音频接口 |
| `sdl/sdl_sound_manager.h` | SDL2_mixer 实现 |

---

### 3.2 状态机系统 (`src/engine/state_machine/`)

状态机采用 **State 模式** 实现游戏状态转换。

```
┌─────────────────────────────────────────────────────────────┐
│                      StateMachine                           │
│  ┌──────────────────────────────────────────────────────┐   │
│  │                    current_state                      │   │
│  └──────────────────────────────────────────────────────┘   │
│                           │                                   │
│          ┌────────────────┼────────────────┐                │
│          ▼                ▼                ▼                │
│    ┌──────────┐    ┌──────────┐    ┌──────────┐               │
│    │  Menu    │    │  Game    │    │ Scores  │               │
│    └──────────┘    └──────────┘    └──────────┘               │
│                          │                                   │
│                    ┌─────┴─────┐                             │
│                    ▼           ▼                             │
│           ┌───────────┐  ┌───────────┐                        │
│           │ Playing  │  │  Paused   │                        │
│           │  State   │  │  State    │                        │
│           └───────────┘  └───────────┘                        │
└─────────────────────────────────────────────────────────────┘
```

**关键类**:

| 类名 | 职责 |
|------|------|
| `StateMachine` | 管理当前状态，调度 update/draw/eventProcess |
| `State` | 状态基类，定义接口 |
| `ContextState<T>` | 模板类，携带上下文（如 Game*） |

**状态转换**:
```cpp
transiteTo(newGameState);    // 切换状态
transiteToNull();            // 切换到空状态
```

---

### 3.3 游戏对象系统 (`src/objects/`)

#### 3.3.1 对象层次

```
Object (基类)
    │
    ├── Brick (砖块)
    ├── Eagle (老鹰/基地)
    ├── Bonus (道具)
    │
    └── Tank (坦克)
            │
            ├── Player (玩家)
            │     └── PlayerState (玩家状态机)
            │           ├── CreatingState
            │           ├── AliveState
            │           ├── PreviewState
            │           └── DestroyedState
            │
            └── Enemy (敌人)
                  └── EnemyState (敌人状态机)
                        ├── CreatingState
                        ├── AliveState
                        └── DestroyedState
```

#### 3.3.2 核心类说明

**Object** (`object.h`):
```cpp
class Object {
public:
    double pos_x, pos_y;           // 位置 (浮点数，支持平滑移动)
    Rect collision_rect;             // 碰撞矩形
    Rect dest_rect;                 // 目标渲染矩形
    Rect src_rect;                  // 纹理源矩形
    SpriteType type;                // 精灵类型
    bool to_erase;                  // 标记删除
};
```

**Tank** (`tank.h`):
```cpp
class Tank : public Object {
    // 移动相关
    double m_speed, m_max_speed;
    Direction m_tank_direction;     // 朝向
    Direction m_moving_direction;   // 移动方向

    // 状态
    unsigned m_lives_count;         // 生命值
    unsigned m_armor_count;         // 护甲等级

    // 子弹
    std::vector<Bullet*> bullets;
    unsigned m_bullet_max_count;

    // 效果 (道具效果)
    std::vector<TankEffect*> m_effects;
};
```

**Bullet** (`bullet.h`):
- 子弹逻辑相对简单，包含发射者引用、速度、方向

#### 3.3.3 效果系统 (TankEffect)

```cpp
TankEffect (基类)
    ├── ShieldEffect      // 护盾 (10秒)
    ├── ShortShieldEffect // 短时护盾
    ├── BoatEffect       // 船只 (可渡水)
    ├── FrozenEffect     // 冰冻 (敌人停止)
    └── OnIceEffect     // 冰面滑行
```

---

### 3.4 应用状态 (`src/app_state/`)

| 状态 | 文件 | 职责 |
|------|------|------|
| Menu | `menu.cpp` | 主菜单，显示 1P/2P/Exit |
| StageSelect | `stage_select.cpp` | 关卡选择 |
| Game | `game.cpp` | 游戏主逻辑 |
| Scores | `scores.cpp` | 分数显示 |

#### Game 内部状态

```cpp
class Game {
    // 内部状态
    StartingState     // 游戏开始动画
    PlayingState      // 游戏进行中
    PauseState        // 暂停
    StageEndingState  // 关卡结束
    GameOverState     // 游戏结束
};
```

---

## 4. 数据流

### 4.1 主循环

```cpp
// sdl_engine.cpp
while (is_running) {
    Uint32 delta_time = getDeltaTime();

    handleEvents(event);      // 处理输入事件
    update(delta_time);      // 更新游戏逻辑
    draw(renderer);          // 渲染画面

    SDL_Delay(15);           // 帧率控制 ~60fps
}
```

### 4.2 事件流

```
SDL_PollEvent()
    │
    ▼
mapSDLEventToEngineEvent()
    │ (转换 SDL 按键码为 KeyCode)
    ▼
StateMachine::eventProcess()
    │
    ▼
current_state->eventProcess()
    │ (当前状态处理事件)
    ▼
Player::handleKeyboardEvent()
    │ (更新按键状态)
    ▼
Player::AliveState::update()
    │ (根据按键状态移动坦克)
    ▼
Tank::updatePosition()
    │ (物理更新)
    ▼
检查碰撞 → 处理碰撞
```

### 4.3 碰撞检测

碰撞检测在 `StageEnvironment::checkCollisionTankWithStage()` 中进行:

1. **AABB 碰撞检测**: 使用 `Rect::intersection()`
2. **碰撞响应**:
   - 子弹击中砖块 → 砖块消失/变弱
   - 坦克碰撞砖块 → 停止移动
   - 坦克碰撞边界 → 停止移动

---

## 5. 配置系统

### 5.1 配置文件

| 文件 | 职责 |
|------|------|
| `appconfig.h/cpp` | 游戏配置（地图大小、速度、键位等） |
| `spriteconfig.h/cpp` | 精灵图配置（纹理坐标、帧动画） |
| `soundconfig.h/cpp` | 音效配置 |

### 5.2 键位配置 (`appconfig.cpp`)

```cpp
// 玩家1: 方向键 + 右Ctrl
// 玩家2: WASD + 左Ctrl
vector<KeyCode> player_1_keys = {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_RCTRL};
vector<KeyCode> player_2_keys = {KEY_W, KEY_S, KEY_A, KEY_D, KEY_LCTRL};
```

---

## 6. 关卡系统

### 6.1 关卡文件格式

```
位置: resources/stages/{0-35}
格式: 26x26 ASCII 字符网格
字符:
    '.' = 空地
    '#' = 砖块
    '@' = 石头
    '%' = 草丛
    '~' = 水
    '-' = 冰
```

### 6.2 加载流程

```cpp
StageEnvironment::loadStage()
    │
    ▼
读取 ASCII 文件
    │
    ▼
解析字符 → 创建对应 Object
    │
    ▼
添加到 m_tile_objects[26][26]
```

---

## 7. 渲染系统

### 7.1 纹理集

游戏使用 **Sprite Sheet** 纹理集，所有精灵绘制在单张图片上:

- 纹理文件: `resources/textures/texture.png`
- 加载方式: `SDL2_image::IMG_LoadTexture()`

### 7.2 精灵配置 (`spriteconfig.h`)

```cpp
struct SpriteData {
    Rect rect;           // 纹理坐标
    int frames_count;    // 动画帧数
    bool loop;           // 是否循环
    Uint32 frame_duration; // 帧间隔
};
```

### 7.3 绘制流程

```
1. clear() - 清屏 (灰色背景)
2. drawFirstLayer() - 绘制底层 (地面、砖块)
3. drawSecondLayer() - 绘制上层 (坦克、子弹)
4. drawEnemy() - 绘制敌人目标线 (debug 模式)
5. drawGameStatusPanel() - 绘制状态栏
6. flush() - 提交渲染
```

---

## 8. 调试与开发

### 8.1 调试按键

游戏中可用的调试按键:

| 按键 | 功能 |
|------|------|
| N | 下一关 |
| B | 上一关 |
| T | 显示敌人目标路径 |
| ENTER | 暂停 |
| F11 | 全屏 |

### 8.2 编译与运行

```bash
# Linux/Mac
make clean all
cd build/bin && ./Tanks

# Windows (MinGW)
mingw32-make.exe clean all
cd build/bin && ./Tanks.exe

# Windows (Visual Studio)
# 打开 Tanks.sln，选择 x64 Debug/Release
# 设置工作目录为 $(OutDir)
```

---

## 9. 扩展开发指南

### 9.1 添加新道具

1. 在 `bonus.h` 添加新类型
2. 在 `spriteconfig.cpp` 添加精灵
3. 在 `Tank` 类添加效果处理

### 9.2 添加新敌人类型

1. 在 `spriteconfig.h` 添加精灵类型
2. 在 `enemy.h/cpp` 实现行为逻辑

### 9.3 添加新关卡

在 `resources/stages/` 添加新文件（0-35）

---

## 10. 常见问题

### Q: 为什么按未绑定键会导致卡死？
A: 需要检查事件处理是否有异常分支，确保所有键都被正确处理或忽略。

### Q: 资源文件找不到？
A: 工作目录必须是 `build/bin/`，相对路径都以此为基础。

### Q: MSVC 编译错误？
A:
- 确保使用 `/permissive-` 或添加显式类型转换
- SDL2 需要 `SDL_MAIN_HANDLED` 预处理定义

---

## 11. 代码统计

| 模块 | 文件数 | 主要类 |
|------|--------|--------|
| engine | 15 | Engine, Renderer, StateMachine |
| objects | 12 | Object, Tank, Player, Enemy |
| app_state | 10 | Menu, Game, Scores |
| config | 3 | AppConfig, SpriteConfig |
| **总计** | **~40** | |

---

*文档版本: 1.0*
*最后更新: 2026-04-06*
