# SpaceDuel24 双人摇杆与开火模块使用说明

版本日期：2026-12-01（团队约定对齐版）。适用芯片：PIC24FJ64GA002，28 脚 SPDIP。本文对应此分支实现，供输入、游戏、显示和板级配置组员共同使用。

本次调整保持团队现有 main、游戏、屏幕、音频、芯片配置及 MPLAB 本地设置原样。交接代码包含输入驱动、`code/demo/main.c` 独立测试入口、`code/examples/dual_player_input.c/.h` 团队包装示例、说明和结果记录。独立 demo 的入口、中断及测试配置仅在定义 `SPACEDUEL_INPUT_DEMO` 时启用，默认不影响团队构建。主机回归入口、模拟头文件和本地工程配置仍不上传。

模块负责人：Puzehan。硬件需求和玩家 1 的实测数据由 Puzehan 提供；当前驱动实现、测试代码与本文使用 OpenAI Codex 辅助生成。代码已保留来源注释。本文是输入模块交接说明，整组最终提交仍须包括课程要求的其他材料。

## 1. 组员先看这里

本模块完成两只摇杆的四轴 ADC 采样、中心校准、死区处理、线性速度映射、两个独立开火键的消抖，以及未读取开火事件的保存。屏幕绘制、飞机位置、边界、子弹、碰撞、得分和音频由对应组员实现。

团队通常只需要以下四个入口：

| 函数 | 何时调用 | 得到什么 |
| --- | --- | --- |
| `board_inputs_init()` | 板级时钟配置后，启动时一次 | 初始化双人输入与 ADC1 |
| `board_inputs_poll()` | 使用共享时间，每 5 ms | 更新双人输入并保存新开火事件 |
| `joystick_get_player()` | 游戏需要输入时 | 指定玩家的原始读数、速度、按键和状态快照 |
| `joystick_take_fire()` | 游戏接受一次开火时 | 取走该玩家一个待处理事件 |

玩家编号使用 `JOYSTICK_PLAYER_1`（值为 0）和 `JOYSTICK_PLAYER_2`（值为 1）。一个 `JoystickState` 同时管理两人，通常定义为静态变量。所有采样、读取和消费放在同一前台主循环；中断仅更新时间。

开火必须通过 `joystick_take_fire()` 处理。`fireDown` 只是消抖后的按住状态；若游戏在每帧看到 `fireDown` 都生成子弹，就会自行造成长按连发。换局时通过 `joystick_reset_fire()` 丢弃旧请求并抑制已按住的键，第 7 节提供双人包装。

## 2. 文件和模块边界

| 文件 | 作用 | 团队接入时 |
| --- | --- | --- |
| `code/joystick/joystick.h` | 公开类型和 11 个摇杆接口 | 游戏可包含此头文件 |
| `code/joystick/joystick.c` | 校准、映射、消抖、事件计数 | 保留并参与编译 |
| `code/drivers/adc.c/.h` | ADC1 初始化和逐通道转换 | 保留，统一 ADC1 所有权 |
| `code/board/pinmap.h` | 六个输入信号、通道和物理脚号 | 与全组引脚分配一致 |
| `code/board/board.c/.h` | 输入 GPIO 和 ADC 硬件适配 | 保留，与团队板级代码合并 |
| `code/demo/main.c` | 自带测试 main、Timer1 和测试配置；需定义 demo 宏 | 仅在独立 demo 目标编译 |
| `code/examples/dual_player_input.c/.h` | 无 main、无 ISR、无配置位的接入包装及声明 | 按团队时基采用或移植，不自动加入固件 |

仓库现有 MPLAB 项目已列出上述驱动源文件，本次不改项目配置。最终由团队现有 `main()` 提供入口，团队提供共享时基和唯一一套芯片配置。输入核心和接入包装不定义 main、中断服务函数或配置位；可独立运行的测试入口另放在 code/demo。使用完整测试程序的构建清单、宏和 Watch 方法见 [独立 demo 说明](joystick-demo.md)。

`board.c/.h`、`pinmap.h`、`adc.c/.h` 在当前分支基线中原本为空，本次填入输入所需实现。将来合并时，如果团队已在这些共享文件中加入其他功能，应逐项合并，保留双方功能，不整文件替换。

## 3. 接线与占用资源

物理脚号按芯片俯视、缺口向上计算。

| 玩家 | 信号 | MCU 功能 | 物理脚号 |
| --- | --- | --- | --- |
| P1 | VRx | RA0 / AN0 | 2 |
| P1 | VRy | RA1 / AN1 | 3 |
| P1 | 独立开火键 | RB4 | 11 |
| P2 | VRx | RB2 / AN4 | 6 |
| P2 | VRy | RB3 / AN5 | 7 |
| P2 | 独立开火键 | RA4 | 12 |

两只摇杆的供电脚接 3.3 V，GND 与 MCU 共地；模块标为 +5V 的供电脚在本项目也接 3.3 V。摇杆自身的 SW 不参与当前实现。

每个开火键将对应 GPIO 接到 GND，并各用一颗外部上拉电阻接到 3.3 V，可沿用现有 2 kΩ。松手读 1，按下读 0。四脚按钮接线时先确认触点：同一导通组的两个脚等效，使用按下才导通的两个触点组；不能仅凭“左边/右边”判断内部连接。

模块占用 ADC1 和上述六个 GPIO。输入适配器将六脚设为输入，只清除 `AD1PCFG` 的 0、1、4、5 位，掩码为 `0x0033`，保留其余模拟/数字配置。轮询会核对六脚输入方向、四个模拟位和 SOSC 状态；配置被覆盖时返回 false，保留最后成功的软件状态，不自动改回共享寄存器。ADC1 中断关闭，采用前台轮询转换。驱动不配置 SPI、PPS、音频或团队时钟。

RB4、RA4 与副振荡器复用，须关闭 SOSC；初始化发现 `SOSCEN=1` 会失败。I2C2 或 PPS 输出不得再次占用这些输入脚。调试用 PGx1 保留物理脚 4、5。

## 4. 默认行为与参数

| 配置 | 默认值 | 含义 |
| --- | --- | --- |
| `deadzone` | 8 | 四轴共用半宽，中心 ±8 个 ADC 计数均输出 0 |
| `debounceMs` | 20 | 按下和松开均须观测到稳定至少 20 ms |
| `centerSamples` | 64 | 启动后每人平均 64 次更新的 X/Y 读数作为中心 |
| `invertX` / `invertY` | false | 可分别反转每位玩家的坐标方向 |

| 玩家/轴 | minimum | 固定默认 center | maximum | 来源 |
| --- | --- | --- | --- | --- |
| P1 X | 0 | 507 | 1022 | 已提供的实测数据 |
| P1 Y | 0 | 504 | 1018 | 已提供的实测数据 |
| P2 X | 0 | 512 | 1023 | 标称初始值 |
| P2 Y | 0 | 512 | 1023 | 标称初始值 |

默认自动校准会覆盖上述 center，端点保持配置值。团队接入统一目标为每 5 ms 采样一次，64 次约需 320 ms，开机时两只摇杆都应松手居中。保留的本地测试 main 仍每 1 ms 采样，约需 64 ms；本次不改该测试入口。初始化时的第一组读数不计入这 64 次平均。

每个玩家独立完成校准，完成后 `ready=true`。校准中移动输出为 0，新开火事件被抑制。若平均中心太靠近端点，则 `calibrationFailed=true`、`ready=false`，松手后可重新校准。该检测不能识别所有“推着杆开机”的情况，仍须按操作要求松手。

设 `centerSamples=0` 可直接使用固定中心。校准值须满足 `minimum < center < maximum <= 1023`，死区必须小于中心到左右端点的距离。`debounceMs` 有效范围为 1~32767，`centerSamples` 为 0~1024。

## 5. 输出数据怎么用

`joystick_get_player()` 将下面的数据复制到 `JoystickPlayerInput`，快照不会自动随之后的轮询变化，需再次调用获取最新值。

| 字段 | 类型 | 单位/含义 |
| --- | --- | --- |
| `rawX`, `rawY` | uint16_t | ADC 原始计数，0~1023 |
| `fireRaw` | uint16_t | 原始按键电平，松手 1、按下 0 |
| `moveX`, `moveY` | int16_t | -100~+100 的整数百分比 |
| `fireDown` | bool | 消抖后是否处于按住状态 |
| `ready` | bool | 该玩家校准完成，可以使用移动和新开火 |
| `calibrationFailed` | bool | 最近一次中心校准失败 |
| `pendingFire` | uint16_t | 尚未消费的有效按下次数 |
| `totalFirePresses` | uint32_t | 累计记录的有效按下次数，供诊断 |
| `fireOverflow` | bool | 待处理计数曾饱和，重新初始化前保持 true |

默认 X 向左为负、向右为正，Y 向上为负、向下为正。与常见屏幕坐标一致；若游戏使用向上为正，可设置对应 `invertY`。输出是速度比例，不是位置、像素数或每帧步长。

设中心为 c、死区为 d、端点为 lo/hi。低于 c-d 的部分按 `-100 * ((c-d)-raw) / ((c-d)-lo)` 映射，高于 c+d 的部分按 `100 * (raw-(c+d)) / (hi-(c+d))` 映射；内部返回 0。实现四舍五入到整数，端点外钳制到 ±100。微小推动可能因死区和整数取整仍输出 0。

游戏应使用自己的最大速度和经过时间：`位移 = moveX / 100 * 最大速度 * dt`。计算时先用 32 位中间值；若用整数位置，保留小数余量，避免低速因每帧整数截断而完全不移动。两个轴独立输出，斜向满推可能得到 (100,100)，斜向限速或归一化由游戏层决定。

## 6. 开火事件的保留与消费

一次稳定的松手到按下产生一个事件。按住任意时长不会重复产生；必须松开并通过消抖后，再按下才能生成下一次。上电已按住时不会生成首次事件，需要松开后再按。

每个玩家单独保存 `pendingFire`，这里保存的是次数，没有每次按下的时间戳。游戏暂时不读取时，轮询仍继续增加计数；查看快照不会清除。`joystick_take_fire()` 成功返回 true 并减 1，空队列返回 false。

例如 P1 连续有效按下三次，游戏一直未消费，则 P1 的 `pendingFire=3`；调用一次后为 2，P2 不受影响。累计值 `totalFirePresses` 不因消费减少。

满 65535 次时待处理计数饱和，额外按下不能继续保存，并置 `fireOverflow`。累计诊断计数为 32 位自然回绕。重新初始化会清空计数和溢出标志；设置校准或重新校准不会清空已有事件。

游戏决定何时接受开火，例如子弹池有空间且冷却结束时才调用 `joystick_take_fire()`。先取出再发现不能发射，会导致这次事件已被消费。换局前先取得当前采样，再对两人分别调用 `joystick_reset_fire()`：队列清空，消抖状态基于当前电平重新建立，已按住或尚未确认的按下都需要稳定松开再按。该操作保留校准和累计诊断数据，不产生子弹。示例 `input_begin_match()` 完成上述步骤；游戏决定何时调用，不在每帧清空事件。

## 7. 团队实际接入示例

以下示例同步保存在 `code/examples/dual_player_input.c`，声明在同目录的 `dual_player_input.h`，不定义 main 或定时器。团队 main 可包含 `../examples/dual_player_input.h`，并显式将示例 .c 加入编译。组员实现 `team_now_ms()`，从全组共享的 1 ms 时基返回低 16 位；若源计数为 32 位，读取应由团队时基接口保证原子性。现有团队接口若名称不同，在接入层适配，不另建第二套时基。示例按 `BOARD_INPUT_POLL_MS=5` 控制采样；将文件移入游戏源代码前调整包含路径。

```c
#include "dual_player_input.h"
#include "../board/board.h"

extern uint16_t team_now_ms(void);

static JoystickState inputs;
static bool input_started;
static bool input_fault;
static uint16_t last_input_ms;

bool input_start(uint32_t actualFcyHz)
{
    JoystickConfig config;
    uint16_t now_ms = team_now_ms();
    joystick_default_config(&config);
    input_started = board_inputs_init(&inputs, &config, actualFcyHz, now_ms);
    input_fault = !input_started;
    last_input_ms = now_ms;
    return input_started;
}

// Call frequently from the foreground; sample on the shared 5 ms schedule.
// Rendering must not block service beyond the team's timing budget.
bool input_service(void)
{
    uint16_t now_ms;
    if (!input_started) {
        return false;
    }
    now_ms = team_now_ms();
    if ((uint16_t)(now_ms - last_input_ms) < BOARD_INPUT_POLL_MS) {
        return !input_fault;
    }
    input_fault = !board_inputs_poll(&inputs, now_ms);
    if (!input_fault) {
        last_input_ms = now_ms;
    }
    return !input_fault;
}

// Read without consuming events. Reject stale input if service was blocked.
bool input_read(uint16_t player, JoystickPlayerInput *out)
{
    return input_started && !input_fault &&
           (uint16_t)(team_now_ms() - last_input_ms) <= BOARD_INPUT_POLL_MS &&
           joystick_get_player(&inputs, player, out) && out->ready;
}

// Call only when the game can accept one shot (slot and cooldown available).
bool input_accept_fire(uint16_t player)
{
    JoystickPlayerInput snapshot;
    return input_read(player, &snapshot) &&
           joystick_take_fire(&inputs, player);
}

// GAME-08: call immediately before starting/restarting a match. Get a fresh
// sample first, then discard old requests and suppress already-held presses.
// Return false if sampling fails; the game should wait or handle the fault.
bool input_begin_match(void)
{
    uint16_t now_ms;
    if (!input_started) {
        return false;
    }
    now_ms = team_now_ms();
    input_fault = !board_inputs_poll(&inputs, now_ms);
    if (input_fault) {
        return false;
    }
    last_input_ms = now_ms;
    return joystick_reset_fire(&inputs, JOYSTICK_PLAYER_1) &&
           joystick_reset_fire(&inputs, JOYSTICK_PLAYER_2);
}
```

主循环先执行输入服务，游戏到更新周期再调用 `input_read(JOYSTICK_PLAYER_1, &p1)` 和 P2 对应版本。获取成功后将速度交给游戏移动逻辑，在满足发射条件时调用 `input_accept_fire()`；显示层从游戏状态绘图。

上例五个包装函数仅属于可选示例，默认不参与 MPLAB 固件编译。板级初始化后调用 `input_start(actualFcyHz)`；每轮前台调用 `input_service()`，内部每 5 ms 采样；读取失败或样本距今超过 5 ms 时 `input_read()` 返回 false，游戏应保持/停止移动并处理故障，不能继续用旧快照更新飞机。`input_begin_match()` 在开始或重开比赛前刷新采样并复位两人开火；返回 true 仅表示该步骤成功，开始游戏还须等待两人的 ready。`input_accept_fire()` 只在游戏能接受一发时调用。驱动本身不自动暂停游戏，`joystick_get_player()` 也不检查样本新鲜度。

## 8. 全部摇杆公开接口

以下十一个函数声明于 `joystick.h`，属于摇杆 API，符合“至少五个公开函数”的数量要求。公共变量和结构体字段不计作函数。除特别说明，布尔返回 true 表示成功，false 表示参数、状态或操作条件不满足。

### 8.1 joystick_default_config

```c
void joystick_default_config(JoystickConfig *config);
```

输出默认配置至 `config`；NULL 时不执行。只准备参数，不初始化硬件或状态。之后可修改配置，再传给初始化函数。

### 8.2 joystick_init

```c
bool joystick_init(JoystickState *state, const JoystickConfig *config,
                   const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                   uint16_t nowMs);
```

`state` 是调用者持有的双人状态，`config` 是配置，`raw` 是两人的初始 X/Y/按键值，`nowMs` 是当前毫秒。校验后复制配置，建立按键状态，清空事件和计数，按设置开始校准。失败时软件状态不变。原始轴数据须在 0~1023；按键 0 表示按下，非 0 均归一为松手。

该函数不操作硬件。实际板子通常由 `board_inputs_init()` 代为调用，已有自定义采样器或软件测试时才直接使用。

### 8.3 joystick_update

```c
bool joystick_update(JoystickState *state,
                     const JoystickRawInput raw[JOYSTICK_PLAYER_COUNT],
                     uint16_t nowMs);
```

提交两人最新原始采样，执行校准、映射、消抖和事件记录。每 1~5 ms 更新一次；未初始化、空指针或轴读数越界时失败且不改状态。相同时间戳不重复处理。

使用无符号 16 位毫秒值，支持 65535 到 0 回绕；相邻服务调用不能相隔完整的 65536 ms 或更久，时间不能人为倒退。长时间暂停后若无法满足这一约定，应由团队重新初始化；初始化会清空待处理事件。

### 8.4 joystick_get_player

```c
bool joystick_get_player(const JoystickState *state, uint16_t player,
                         JoystickPlayerInput *out);
```

复制指定玩家快照到 `out`，不消费事件。玩家编号只能为 0/1。未初始化或参数无效时返回 false，`out` 保持原值。返回 true 只代表读取成功，还须检查 `out->ready`；它不代表刚完成了新硬件采样。

### 8.5 joystick_take_fire

```c
bool joystick_take_fire(JoystickState *state, uint16_t player);
```

有待处理事件时消费一个并返回 true；无事件、无效玩家或状态时返回 false。不会因按键仍按住而重复产生事件。重新校准期间已有事件仍保留，游戏若要求校准完成才能发射，消费前检查 `ready`。

### 8.6 joystick_set_calibration

```c
bool joystick_set_calibration(JoystickState *state, uint16_t player,
                              const JoystickPlayerConfig *calibration);
```

为一个玩家设置 X/Y 端点、中心和方向。有效设置立即取消该玩家自动校准、置 `ready=true`、清除校准失败，并按最近原始读数重新映射；保留待处理事件。无效值返回 false 且不改状态。此接口不修改全局死区、消抖或采样次数。

### 8.7 joystick_recalibrate

```c
bool joystick_recalibrate(JoystickState *state, uint16_t player);
```

清除该玩家中心累加值并重新开始平均，期间移动为 0，保留已有事件；端点和方向不变。调用前让该玩家松手。`centerSamples=0`、玩家编号或状态无效时返回 false。只启动校准，需继续轮询后才完成。

### 8.8 joystick_map_axis

```c
int16_t joystick_map_axis(uint16_t raw,
                          const JoystickAxisCalibration *calibration,
                          uint16_t deadzone);
```

将单轴原始值按配置映射到 -100~+100，最近整数取整。超出端点钳制，中心死区含两个边界。校准指针为空或参数不合法时返回 0，无状态、无硬件操作；上层双人更新已自动调用它。

### 8.9 joystick_button_init

```c
void joystick_button_init(JoystickButtonState *state,
                          uint16_t rawLevel, uint16_t nowMs);
```

用当前电平和时间初始化单个按键的消抖状态；NULL 不执行。每个按键需要独立状态。上电按住不会凭空产生一个按下事件。双人初始化已自动为两个键调用。

### 8.10 joystick_button_update

```c
uint16_t joystick_button_update(JoystickButtonState *state,
                                uint16_t rawLevel, uint16_t nowMs,
                                uint16_t debounceMs);
```

提交单个按键电平、当前时间和 1~32767 ms 消抖间隔。仅确认松手到按下的那次更新返回 1，其余返回 0；NULL 或无效消抖值返回 0 且不改状态。按下、松开都消抖，时间回绕约定同前。

这是瞬时返回事件的基础函数，本身不排队。双人 `joystick_update()` 已负责将它的有效事件转成保留计数。游戏应使用 `joystick_take_fire()` 消费双人事件。

### 8.11 joystick_reset_fire

```c
bool joystick_reset_fire(JoystickState *state, uint16_t player);
```

用于 GAME-08 换局边界。调用前提交当前采样；函数丢弃该玩家 pendingFire，按最后一次原始按键电平重新初始化消抖，fireDown 随该电平建立。已按住或尚在消抖中的旧按下不会在新局补发，需要稳定松开后再按。保留轴校准、ready、移动值、totalFirePresses 和 fireOverflow，另一玩家不变；无效状态或玩家返回 false，不改状态。两位玩家各调用一次，或采用 input_begin_match()。日常读取仍使用 take_fire，正常游戏轮询不自动清空事件。

## 9. 硬件适配和 ADC 接口

### board_inputs_init

```c
bool board_inputs_init(JoystickState *state, const JoystickConfig *config,
                       uint32_t instructionHz, uint16_t nowMs);
```

配置六个输入脚、四个模拟位、ADC1，读取两人初始输入，再调用 `joystick_init()`。`instructionHz` 为真实指令时钟 FCY，支持 1,000,000~16,000,000 Hz，不是直接填写振荡器频率 FOSC。

空参数、SOSC 开启、不支持的频率、ADC 失败或无效配置都会返回 false。失败时软件状态不变，但 ADC/GPIO 可能已经改动；初始化失败后先解决问题并重试，不应直接开始轮询。

### board_inputs_poll

```c
bool board_inputs_poll(JoystickState *state, uint16_t nowMs);
```

先检查四个模拟位、六脚输入方向和 SOSC 状态，再依次读取 AN0、AN1、AN4、AN5 和两个开火电平；全部成功才提交双人更新，失败不会提交部分玩家新数据。相同时间戳在引脚检查通过后返回 true 并跳过采样。返回 false 时原输入状态保留，上层须处理旧值并恢复正确板级配置。该检查不验证 PPS 的全部路由；PPS 仍由团队板级初始化和 BOARD-02 实物检查保证。

### adc_init / adc_read

```c
bool adc_init(uint32_t instructionHz);
bool adc_read(uint16_t channel, uint16_t *out);
```

底层接口通常不由游戏直接调用。`adc_init` 配置供电参考、单通道转换、16 TAD 采样时间，按 FCY 计算 ADC 时钟，TAD 至少 1 us；不设置 GPIO 模式。

`adc_read` 的物理通道可为 0~5 或 9~12，成功写回 0~1023。无效参数、ADC 未开启或有限等待超时返回 false，`out` 不变。该调用会等待一次转换，不是后台异步采样；消抖和校准本身不采用延时等待。ADC1 不能由其他模块同时重配或转换。

## 10. 基础与进阶使用

### 最小接入方式

保留团队已有 main 和板级初始化，按第 3 节接线。板级时钟配置完成后调用一次 `board_inputs_init()`，由共享时基安排每 5 ms 调用 `board_inputs_poll()`。两只摇杆保持松手，分别获取 `JoystickPlayerInput` 快照，待 ready=true 后使用速度和开火接口。第 7 节给出了完整调用包装，换局时显式复位旧事件。单独测试硬件时另用 code/demo/main.c，按 [demo 说明](joystick-demo.md) 构建，不替换团队 main。

### 启动前改配置

```c
JoystickConfig config;
joystick_default_config(&config);
config.deadzone = 8u;
config.debounceMs = 20u;
config.centerSamples = 64u;
config.players[JOYSTICK_PLAYER_2].invertY = true;
// 接着将 config 传给 board_inputs_init()。
```

这是根据安装方向反转 P2 的示例，默认驱动不反转。若采用固定中心，将 `centerSamples` 设为 0，并填写实测中心。初始化复制配置，之后修改本地 `config` 不会改变正在运行的状态；修改死区或消抖需使用新配置重新初始化，届时事件计数重置。

### 运行中应用校准和重新居中

```c
JoystickPlayerConfig measured;
measured.x = (JoystickAxisCalibration){0u, 507u, 1022u};
measured.y = (JoystickAxisCalibration){0u, 504u, 1018u};
measured.invertX = false;
measured.invertY = false;
bool applied = joystick_set_calibration(
    &inputs, JOYSTICK_PLAYER_1, &measured);
// 使用 applied 检查参数是否被接受。

// 在玩家松手居中时启动，之后仍须持续 input_service()。
bool started = joystick_recalibrate(&inputs, JOYSTICK_PLAYER_1);
// 使用 started 检查是否允许自动校准，再等待 ready。
```

P2 也通过同一接口传入自己的实测数值，不能将 P1 的实测数据视为 P2 的测量结果。校准值只存在 RAM，本实现不写 Flash，上电后重新使用配置和自动校准。

### 单独验证映射和消抖基础函数

```c
JoystickAxisCalibration axis = {0u, 512u, 1023u};
int16_t percent = joystick_map_axis(1023u, &axis, 8u); // +100

JoystickButtonState key;
joystick_button_init(&key, 1u, 0u);
uint16_t first = joystick_button_update(&key, 0u, 1u, 20u); // 0
uint16_t event = joystick_button_update(&key, 0u, 21u, 20u); // 1
uint16_t held = joystick_button_update(&key, 0u, 22u, 20u); // 0
```

以上模拟电平变化以展示时间语义，实物运行仍应每 1~5 ms 提交新采样。自定义采样器或软件测试可向 `joystick_init/update` 传入两个元素的 `JoystickRawInput` 数组，按玩家 0/1 分别填写 x、y 和 fireLevel；实际板子采用 board 接口时无需重复调用这两个底层处理函数。

## 11. 团队合并必须统一的地方

| 项目 | 本次输入库提供 | 团队接入责任 |
| --- | --- | --- |
| main | 不提供或修改入口 | 由游戏主循环持有输入状态并调用接口 |
| 指令时钟 | 根据传入 FCY 配置 ADC | 板级初始化确定真实 FCY，范围 1~16 MHz |
| 共享时间 | 接受 uint16_t 毫秒时间戳；目标 5 ms 采样 | 保留团队 1 ms 时基及 ISR，并保障时间读取正确 |
| Timer 参数 | 不设置任何定时器 | 按最终 FCY 配置 1 ms 时基；例如 16 MHz、1:8 时 PR1=1999 |
| 配置位 | 不提供或覆盖芯片配置 | 全组保留一套配置，关闭 SOSC，调试接口与接线一致 |
| ADC1 | 输入模块独占 | 其他 ADC 用途需要共同调度 |
| 模拟模式 | AN0/AN1/AN4/AN5 为模拟输入 | 屏幕初始化保留这些位，不整体覆盖为全数字 |
| 显示耗时 | 轮询检查输入模式；示例拒绝超时快照 | 分块刷新，保持输入服务间隔不超过 5 ms |

当前适配器检测到模拟模式或输入方向被覆盖时会返回 false，保留软件状态，不自行重写共享配置。若屏幕初始化执行 `AD1PCFG=0xFFFF`，由团队板级代码解决覆盖后再采样，不能忽略错误继续使用旧值。资源文档原有 5~10 ms 是规划，本输入接入取其与既有 1~5 ms 支持范围的交集 5 ms，并写入 BOARD_INPUT_POLL_MS；现场响应仍需 PERF-01 测量。

输入适配层不选择 FRC/PLL，不定义 board_init 或 board_millis，不设置 PPS，也不增加 Timer1 ISR。architecture.md 中的完整板级启动由团队共享实现；组员合并本文件中的 board_inputs_* 即可保留输入功能。最终 FCY 以团队实际时钟为准，传入 4 MHz 和 16 MHz 均受支持，不因屏幕曾假定 16 MHz 就自动切换芯片时钟。

按键消抖不使用固定延时，但依赖持续服务。屏幕长时间阻塞时，短按可能完全发生在两次采样之间而无法检测；保留事件解决的是“已经检测到、游戏尚未读取”的情况。

## 12. 团队调试观察与实物验收

| 快照字段 | 查看内容 |
| --- | --- |
| `ready`, `calibrationFailed` | 校准结果 |
| `rawX`, `rawY`, `fireRaw` | 原始轴读数、按钮电平 |
| `moveX`, `moveY` | 有符号速度百分比 |
| `fireDown` | 消抖后的按住状态 |
| `pendingFire`, `totalFirePresses` | 保留事件和累计有效按下次数 |

在团队调用 `joystick_get_player()` 后的下一条语句打断点，通过 Watch 查看传入的 P1/P2 快照变量。变量名取决于团队调用层，输入核心不额外导出 `player1Input`、`adcXRaw` 或消费命令等测试全局变量；这些观察变量由独立 code/demo/main.c 提供，详见 [Watch 操作](joystick-demo.md#4-watch-与测试顺序)。

测试消抖必须让程序连续运行，再暂停查看累计次数。持续在每个采样点暂停，会改变实物变化与软件时基的关系。测试事件保留时由调用层暂时不消费，然后通过 `joystick_take_fire()` 逐个读取；已保存的快照不会自动更新，消费后需重新获取。

推荐实物验收顺序：

1. 开机松手，两人的 `ready` 都变为 true，中心附近 moveX/moveY 为 0。
2. 各自上下左右推动，原始值变化，速度符号正确，接近端点达到满幅；实测更新 P2 校准值。
3. 两人同时斜向推动，确认两套状态相互独立。
4. 分别按键，确认 raw 松手 1、按下 0；一次稳定按下计数增加 1。
5. 长按至少一秒，累计计数保持；稳定松开后再按，增加一次。
6. 连续点击三次而不消费，检查 pendingFire 增加 3；消费 P1 一次不改变 P2。
7. 接入屏幕后重复以上操作，确认刷新期间响应和采样间隔符合要求。

## 13. 软件验证与当前边界

硬件测试 main 已共享到 code/demo/main.c，可按独立 demo 说明编译和烧录；主机测试 main 和模拟头文件仍仅在本地，不加入固件。分支同时共享软件结果记录。以下示例编译命令可从仓库根目录运行，不把示例自动加入 MPLAB。详细记录、编译器信息和待测硬件项目见 `test-results/input-alignment-2026-12-01.md`；主机回归的原始执行命令保存在结果文本中，但该测试入口不随本次交付。

从仓库根目录可编译检查无 main 接入示例（只生成目标文件，不链接、不运行）：

```bash
cc -std=c99 -Wall -Wextra -Werror \
  -c code/examples/dual_player_input.c \
  -o /tmp/spaceduel24-input-example.o

```

| 验证 | 当前记录 |
| --- | --- |
| 输入代码与本地测试入口的 XC16 生产和 SNAP 调试构建 | 已通过；现已将带测试配置的独立入口共享到 code/demo/main.c，默认禁用 |
| 双人映射、自动校准、独立事件、延迟消费、多次排队 | 软件测试通过 |
| 长按、时间回绕、无效输入、重新校准、计数饱和 | 软件测试通过 |
| ADC 顺序、GPIO 配置、模拟位保留和采样失败状态保留 | 模拟寄存器/ADC 测试通过 |
| P1 原始轴读数和按键高低电平 | 已有用户提供的实物结果 |
| P2 实物端点、双人完整消抖和屏幕/游戏集成 | 仍需实物联调 |
| BOARD-03 模拟位覆盖、5 ms 调度、GAME-08 输入边界复位 | 2026-12-01 主机模拟测试通过；对应整机测试仍待运行 |

此前本地独立测试调试构建记录为程序 4851 字节、静态数据 266 字节（含调试保留）。该记录包含未提交的测试入口，不代表输入库自身或最终游戏的内存占用，也不是运行时栈峰值。驱动不动态分配内存。`JoystickState` 的尺寸应以目标编译器结果为准，主机和 PIC24 不一定相同。

当前交接提供双人输入模块、独立硬件 demo、接口文档和无 main 接入示例，整组游戏由团队现有应用接入。课程对最终 API 文档、基础/进阶示例、演示材料和 AI 使用的要求仍应按最终交付检查；本文和源文件已注明 AI 辅助来源。

## 14. 常见问题

| 现象 | 优先检查 |
| --- | --- |
| 按键始终 0 或 1 | 外部上拉、共地、按钮触点组、GPIO 接线和 SOSC |
| 初始化失败 | board_inputs_init 返回值、SOSC、真实 FCY、配置范围和 ADC 状态 |
| 摇杆不 ready | 先连续运行够 64 次更新；检查 calibrationFailed 和是否推着杆校准 |
| 中心慢慢漂移 | 重新居中校准，核对实测中心和死区，检查供电与接触 |
| 推动有原始变化但游戏不移动 | ready、死区、速度是否为 0、游戏整数截断和坐标更新 |
| 方向与画面相反 | 对应玩家 invertX/invertY 及游戏坐标方向 |
| 长按不断发射 | 游戏是否每帧使用 fireDown 发射；应消费事件 |
| pendingFire 不下降 | get_player 只查看，需 take_fire 消费 |
| 屏幕启动后输入异常 | AD1PCFG、TRIS、PPS 是否覆盖输入配置 |
| 屏幕刷新时漏短按 | 前台长时间阻塞，分块显示并缩短输入服务间隔 |

接口声明以当前 `joystick.h`、`board.h`、`adc.h` 为准。修改共享引脚、时钟、死区或事件规则时同步更新本文与验收记录。

## 15. 对齐的团队约定

- [chen9430_SN 架构约定](https://github.com/humgzan/SpaceDuel24/blob/chen9430_SN/docs/architecture.md)：ADC 只做采样，摇杆模块处理映射和按键，board 共享时钟/引脚/时基，游戏负责换局。
- [chen9430_SN 资源规划](https://github.com/humgzan/SpaceDuel24/blob/chen9430_SN/docs/resources.md)：六个输入脚不变，Timer1 为共享 1 ms 时间，Timer2 留给音频；输入按 5 ms 服务，实际 FCY 由团队确认。
- [chen9430_SN 测试规范](https://github.com/humgzan/SpaceDuel24/blob/chen9430_SN/docs/testing.md)：JOY-01~07、BOARD-02/03、GAME-08 输入边界和 PERF-01 分开记录软件与实物结果。主机通过不等于实物通过。
