# 双人输入 PR 交付清单

本清单说明 PR #3 中已经交付的输入模块、独立 demo、接入示例和文档。本次补充只恢复旧示例原路径并新增此清单；现有文件保持原样，已有提交历史保留。所有内容集中在同一个 PR，不创建其他 PR，不合并 main。

## 输入驱动

| 路径 | 用途 |
| --- | --- |
| `code/joystick/joystick.c/.h` | 双人校准、死区、线性映射、消抖、开火事件保留及换局复位 |
| `code/drivers/adc.c/.h` | PIC24 ADC1 原始采样 |
| `code/board/board.c/.h` | 输入初始化、轮询、引脚状态检查和共享时基参数约定 |
| `code/board/pinmap.h` | 六个输入信号的引脚与 ADC 通道定义 |

## 独立硬件 demo

入口：`code/demo/main.c`。它是原本本地测试 main 的独立副本，不替换 `code/app/main.c`。测试配置和 Timer1 仅在独立 demo 目标定义 `SPACEDUEL_INPUT_DEMO` 时启用。

仅在独立 demo 工程中添加以下四个源文件：

```text
code/demo/main.c
code/board/board.c
code/drivers/adc.c
code/joystick/joystick.c
```

接线、宏定义、构建和 Watch 操作见 [demo 说明](joystick-demo.md)。不同时链接团队 main、其他 Timer1 ISR 或团队 config_bits.c。

## 团队接入示例

- `code/examples/dual_player_input.c/.h`：供组员选择采用的接入包装及头文件，使用团队现有毫秒时基；没有 main 或定时器中断。
- `docs/examples/dual_player_input.c`：原文档示例恢复并保留，内容与目录调整前的 6858ed7 版本逐字节一致。

两个位置是同一套接入包装的副本。组员采用其中一个即可，不把两份 .c 同时加入编译，以免重复定义 input_start、input_service 等函数。新接入优先使用 code/examples 下的 .c/.h；保留旧路径是为了不删除原有内容。

## 说明和验证记录

| 路径 | 内容 |
| --- | --- |
| `docs/joystick-integration.md` | 完整接口、参数、方向、事件和团队接入约定 |
| `docs/joystick-demo.md` | 独立 demo 构建与硬件观察步骤 |
| `docs/resources.md` | 全组资源分配约定 |
| `docs/testing.md` | 测试清单与结果入口 |
| `docs/test-results/input-alignment-2026-12-01.md` | 输入对齐的软件验证记录与待测硬件项目 |
| `docs/test-results/software-validation-2026-12-01.txt` | 软件验证结果 |
| `docs/test-results/demo-layout-2026-12-01.md` | 独立 demo 和新示例路径的构建验证 |

原有驱动、文档、main、芯片配置和工程设置均保留；这次补充不修改它们。主机测试入口、模拟头文件、本地工程设置和构建产物仍不上传。此前按要求保留本地的内部重复检查精简也不混入本次补充提交。

软件编译和回归通过的记录不等于实物验收通过。双人实物、真实屏幕/游戏接入和测量时间预算仍需按测试清单完成。
