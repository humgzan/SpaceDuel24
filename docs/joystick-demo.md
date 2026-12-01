# 双人摇杆独立演示与团队接入示例

目录约定：`code/demo/main.c` 是可独立构建的硬件测试入口；`code/examples/dual_player_input.c/.h` 是供团队游戏调用的包装示例；说明保存在现有 `docs/`，不另建同义的 `doc/`。这些示例由 OpenAI Codex 辅助整理，P1 接线与测量由 Puzehan 提供。

## 1. 两种用法

| 目标 | 采用哪些文件 | 需要团队提供什么 |
| --- | --- | --- |
| 单独烧录测试双人摇杆和按钮 | `code/demo/main.c` 与三个输入模块 `.c` | 硬件接线和调试器；demo 自带测试时钟、配置位和 Timer1 |
| 把输入接到团队游戏 | 输入模块，加可选 `code/examples/dual_player_input.c/.h` | 团队 main、板级时钟/配置、共享毫秒接口 `team_now_ms()` |

Demo 不调用游戏、屏幕或音频。接入示例没有 main、ISR 或配置位，不能单独烧录。两者默认都没有加入仓库 MPLAB 项目的源文件清单；本次不修改团队工程配置。

## 2. 独立 demo 的构建方式

建议在另一个目录新建 MPLAB X Standalone Project，选择 PIC24FJ64GA002、实际的编程/调试工具和 XC16。仅将下面四个现有源文件作为链接源文件添加：

```text
code/demo/main.c
code/board/board.c
code/drivers/adc.c
code/joystick/joystick.c
```

头文件保留原目录，相对包含路径会自动找到。将 `SPACEDUEL_INPUT_DEMO` 加到这个独立 demo 项目的 XC16 预处理宏定义中。没有定义此宏时，demo/main.c 不生成入口、中断或配置位，因此不会在普通团队构建里引入第二套定义。

该 demo 自带测试配置：FRC、标称 FCY=4 MHz、关闭看门狗/JTAG、PGx1 调试接口；Timer1 用 1:8、PR1=499 生成标称 1 ms 时间。不要同时链接团队的 `code/app/main.c`、`code/board/config_bits.c`、其他 Timer1 ISR 或 `code/examples/dual_player_input.c`。demo 不需要 `team_now_ms()`。

执行 Clean and Build，然后 Debug Project 或烧录运行。以上宏仅在独立 demo 目标中定义，不向团队工程添加它。构建产物保留在本机，不提交。

## 3. 接线

PIC24FJ64GA002，28 脚 SPDIP，俯视缺口向上。

| 信号 | GPIO / ADC | 物理脚号 |
| --- | --- | --- |
| P1 VRx | RA0 / AN0 | 2 |
| P1 VRy | RA1 / AN1 | 3 |
| P1 独立开火键 | RB4 | 11 |
| P2 VRx | RB2 / AN4 | 6 |
| P2 VRy | RB3 / AN5 | 7 |
| P2 独立开火键 | RA4 | 12 |

两只摇杆均接 3.3 V 和共地，SW 留空。每个开火键将其 GPIO 接到地，各用外部上拉电阻接到 3.3 V，可沿用 2 kΩ。松手读 1、按下读 0。PGx1 使用物理脚 4/5。

## 4. Watch 与测试顺序

先禁用旧断点，两只摇杆松手，连续运行约一秒，再 Pause。demo 每 1 ms 采样，默认中心平均 64 次；团队接入示例每 5 ms 采样时约需 320 ms，不要混淆。

添加并展开 `player1Input`、`player2Input`，以及 `inputError`、`consumeP1Fire`、`consumeP2Fire`。

| 字段 | 预期 |
| --- | --- |
| `ready` / `calibrationFailed` | 校准完成为 1 / 0 |
| `rawX` / `rawY` | 原始 0..1023 计数；中心及端点以各自实测为准 |
| `moveX` / `moveY` | 松手在死区内为 0；向右/下为正，范围 -100..+100 |
| `fireRaw` | 松手 1、按下 0 |
| `pendingFire` | 尚未消费的有效按下次数 |
| `totalFirePresses` | 累计有效按下次数 |
| `inputError` | 正常为 0；初始化或采样失败为 1 |

每次 Continue 后推动并保持，再 Pause 看速度。分别测试两人和同时操作。按住开火键一秒，累计只增加一次；继续按住不增加，稳定松开后再按增加一次。连续点击几次而不消费，pendingFire 应保留对应次数。

暂停时把 `consumeP1Fire` 改为 1，再 Continue，下一次更新会消费 P1 一个事件并自动清零该命令；P2 使用 `consumeP2Fire`。累计次数不会因消费而减少。

需要快照断点时，搜索 demo/main.c 中 `WATCH BREAKPOINT` 的 Nop；先让校准完成再启用。初始化错误可在 `INIT ERROR BREAKPOINT` 观察。检查消抖/长按时连续运行后暂停，避免每个采样点都停住。

保留了旧 P1 Watch 别名 adcXRaw、adcYRaw、fireButtonRaw、speedX、speedY、firePressed 和 firePressCount。firePressed 表示队列非空，并不是一帧脉冲。尚无 P2 实测端点时仍使用标称 0..1023；上板后记录各自测量并按需校准。

## 5. 团队 main 怎样采用接入示例

团队可显式将 `code/examples/dual_player_input.c` 加到其固件编译清单，在 `code/app/main.c` 中包含：

```c
#include "../examples/dual_player_input.h"
```

由团队现有板级代码提供 `uint16_t team_now_ms(void)`，共用现有 1 ms 时基；时钟和共享时间读取应由团队保证正确。无需把 demo 的 Timer1 或配置位复制过去。

调用顺序：板级启动后一次 `input_start(actualFcyHz)`；主循环频繁调用 `input_service()`，内部每 5 ms 采样；游戏更新时 `input_read()` 获取两人有效快照；有子弹槽且冷却结束时调用 `input_accept_fire()`；开始/重开比赛时一次 `input_begin_match()` 清旧事件，实际开始游戏还需等两人 ready。

输入故障或过旧时包装读取返回 false，不继续使用旧值。游戏负责速度单位、位置边界、冷却、子弹和碰撞。完整参数约定见 [接口说明](joystick-integration.md)。示例的函数声明已集中在 `code/examples/dual_player_input.h`。

## 6. 验证范围

独立 demo 的编译/链接通过，只证明软件构建成功，不代表新接线或双人实物验收通过。物理测试仍按 JOY-01..07、BOARD-02/03 和 PERF-01 记录；接入屏幕/游戏后重测。主机回归入口与模拟头文件继续仅留本地。
