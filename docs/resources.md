# Hardware Resources

This document records the pin map, peripheral assignments, and resource budgets for the PIC24FJ64GA002 in the 28-pin SPDIP package.

The assignments describe the integrated firmware. Timing values follow the configured instruction clock. See the [test record](testing.md#integrated-game-validation) for functional results and outstanding measurements.

## Wiring diagrams

The [academic view](../hardware/wiring/academic.png) groups pins by function and follows LTspice drawing conventions. Black squares mark junctions. Open triangles indicate common ground. Both PWM labels identify the same connection from PIC24 pin 16 to R1.

![Signal path from the PIC24, joysticks and ST7796 to the LM386 and speakers](../hardware/wiring/academic.png)

<details>
<summary>Show the pictorial wiring reference</summary>

The [pictorial view](../hardware/wiring/pictorial.png) shows the ICs from above with their notches facing up. Follow the printed signal labels on each module.

![Component and pin layout with two joysticks and two speakers](../hardware/wiring/pictorial.png)

</details>

- **Controls.** Power both joysticks from 3.3 V. Connect each built-in SW to its own active-low input with a separate 10 kΩ pull-up to 3.3 V. Pin 11 fires for player 1 and pin 12 for player 2.
- **Display.** On the project module, VCC and LED/BL both connect to 3.3 V. Reserve pins 4 and 5 for the SNAP programmer.
- **Audio.** The LM386 uses 5 V and shares ground with the controller. See [amplifier and speakers](audio/integration.md#amplifier-and-speakers) for the parallel resistor and speaker pairs.

## 1. Chip pin allocation

Pin numbers refer to the 28-pin SPDIP package in the [Microchip pin diagram](https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf#page=2). Assigned signals reflect the firmware configuration.

| Pin | Signal | Project use | Status |
| --- | --- | --- | --- |
| 1 | MCLR | Reset and programming | Reserved |
| 2 | RA0 / AN0 | P1 joystick X | Assigned |
| 3 | RA1 / AN1 | P1 joystick Y | Assigned |
| 4 | RB0 / RP0 / AN2 / PGED1 | ICSP data | Reserved |
| 5 | RB1 / RP1 / AN3 / PGEC1 | ICSP clock | Reserved |
| 6 | RB2 / RP2 / AN4 | P2 joystick X | Assigned |
| 7 | RB3 / RP3 / AN5 | P2 joystick Y | Assigned |
| 8 | VSS | Ground | Reserved |
| 9 | RA2 / OSCI | Clock connection if needed | Unused with FRCPLL |
| 10 | RA3 / OSCO | Clock connection if needed | Unused with FRCPLL |
| 11 | RB4 / RP4 | P1 fire button | Assigned |
| 12 | RA4 | P2 fire button | Assigned |
| 13 | VDD | Supply | Reserved |
| 14 | RB5 / RP5 | Spare | Unassigned |
| 15 | RB6 / RP6 | Spare | Unassigned |
| 16 | RB7 / RP7 | OC1 audio output | Assigned |
| 17 | RB8 / RP8 | SPI1 SCK output to TFT | Assigned |
| 18 | RB9 / RP9 | SPI1 SDO output to TFT | Assigned |
| 19 | DISVREG | Regulator control | Reserved |
| 20 | VCAP / VDDCORE | Core regulator capacitor | Reserved |
| 21 | RB10 / RP10 / PGED2 | TFT CS | Assigned |
| 22 | RB11 / RP11 / PGEC2 | TFT DC | Assigned |
| 23 | RB12 / RP12 / AN12 | TFT RESET | Assigned |
| 24 | RB13 / RP13 / AN11 | Spare | Unassigned |
| 25 | RB14 / RP14 / AN10 | Optional UART1 TX | Reserved |
| 26 | RB15 / RP15 / AN9 | Optional UART1 RX | Reserved |
| 27 | VSS | Ground | Reserved |
| 28 | VDD | Supply | Reserved |

The board grounds DISVREG (pin 19) and connects a 10 µF capacitor from VCAP (pin 20) to ground. PGx1 handles programming and debugging. The TFT uses the pins shared with PGx2.

## 2. On-chip resource allocation

The device provides 8 KB SRAM, five 16-bit timers, five output compare channels, five input capture channels, two SPI modules, two UART modules, and two I2C modules. Ten external ADC channels are available in the 28-pin package.

| Resource | Project use | Configuration location | Status |
| --- | --- | --- | --- |
| ADC1 | Sample the four joystick axes | `code/drivers/adc.c` | Assigned |
| SPI1 | TFT communication | `code/drivers/spi.c` | Assigned |
| SPI2 | Spare | TBD if used | Unassigned |
| UART1 | Optional serial debug output | Add `code/drivers/uart.c/.h` if needed | Reserved |
| UART2 | Spare | TBD if used | Unassigned |
| I2C1 / I2C2 | Spare | TBD if used | Unassigned |
| OC1 | Audio PWM output on RB7/RP7 | `code/audio/audio.c` | Assigned |
| OC2–OC5 | Spare | TBD if used | Unassigned |
| IC1–IC5 | Spare | TBD if used | Unassigned |
| External / change notification interrupts | Fire switches use polling | TBD if needed | Unassigned |

[pinmap.h](../code/board/pinmap.h) defines joystick pins and ADC channels. [board.c](../code/board/board.c) maps SPI1. [board.c](../code/board/board.c) maps OC1 and initializes the input adapter.

## 3. Clock and configuration bits

| Setting | Agreement | Location |
| --- | --- | --- |
| Instruction frequency | Nominal 16 MHz, `RCDIV = 0`. Wait for PLL lock before starting Timer1. | `code/board/board.c` and `board.h` |
| Oscillator | FRCPLL, primary oscillator disabled | `code/board/config_bits.c` |
| Analog inputs | AN0, AN1, AN4 and AN5. Set only AN12 to digital for TFT reset during display setup. | `code/board/board.c` and `board.c` |
| PPS | RP8 and RP9 for SPI1, then RP7 for OC1. Separate unlock cycles require `IOL1WAY = OFF`. | `code/board/board.c`, `board.c` and `config_bits.c` |
| Debug | PGx1, JTAG disabled | `code/board/config_bits.c` |

When `FCY` changes, recalculate timer periods, SPI speed, PWM settings, and software delays.

## 4. Timer allocation

All three timers use a 1:1 prescaler at `FCY = 16 MHz`. The period in instruction cycles is `PRn + 1`.

| Timer | Period register | Function | Interrupt |
| --- | --- | --- | --- |
| Timer1 | 15,999 | Shared 1 ms timestamp for input, game and display | Priority 4 |
| Timer2 | 255 | OC1 PWM carrier at 62.5 kHz | Disabled |
| Timer3 | 1,279 | One audio sample every 80 µs, or five PWM periods | Priority 3 |
| Timer4 and Timer5 | Unused | Available | Disabled |

Timer1 wraps its 16-bit millisecond count every 65.536 s. The foreground uses unsigned differences to measure intervals across rollover. Audio owns Timer2, Timer3 and OC1.

## 5. Interrupt rules

| Interrupt | Initial use | Code location | Configured priority |
| --- | --- | --- | --- |
| Timer1 | Advance the shared timestamp | `code/board/board.c` | 4 |
| ADC1 | Polling | `code/drivers/adc.c` | Disabled |
| SPI1 | Polling | `code/drivers/spi.c` | Disabled |
| Timer2 / OC1 | Hardware PWM | `code/audio/audio.c` | Disabled |
| Timer3 | Mix one sample and update OC1 duty cycle | `code/audio/audio.c` | 3 |
| UART1 RX/TX | Decide if serial logging is added | Future UART driver | TBD |

Apply these rules when enabling an interrupt:

- Give each vector one ISR definition.
- Record its priority and purpose here.
- Keep ISRs short. Update counters, capture data, or set flags.
- Run game logic, rendering, and sound selection in the main loop.
- Avoid delays, screen transfers, and formatted logging inside ISRs.
- Clear the interrupt flag as required by the peripheral.
- Mark ISR-shared variables appropriately and protect multi-step access.

A 32-bit timestamp needs a protected read on this 16-bit MCU. The shared time function should provide that protection for its callers.

## 6. SRAM budget

The PIC24FJ64GA002 has 8,192 bytes of SRAM.

The following values are planning limits. Measure the linked build and runtime stack use before treating them as confirmed.

| Use | Proposed budget |
| --- | --- |
| Game state, players, and fixed projectile pool | 1,536 bytes |
| Joystick samples, calibration, and debounce state | 256 bytes |
| Audio playback state and event storage | 256 bytes |
| Display working buffers | 1,024 bytes |
| Other mutable globals and optional debug buffers | 512 bytes |
| Runtime stack allowance | 2,048 bytes |
| Unassigned margin | 2,560 bytes |
| **Total** | **8,192 bytes** |

### Storage rules

- Use a fixed maximum number of projectiles.
- Reuse small display buffers.
- Keep large temporary arrays out of function-local storage.
- Avoid dynamic allocation in the initial implementation.
- Define shared bitmap and music tables once.
- Prefer declarations in headers and definitions in one source file.
- Check where XC16 places constant assets in the final build.

With the appropriate XC16 constant-memory model, initialized static-duration `const` assets can be stored in program memory. Verify placement in the map file.

A 320 × 480 RGB565 full-screen buffer would require 307,200 bytes. Use the TFT's display memory and local updates.

The linked game uses 1,548 bytes of static data in the [recorded production build](testing.md#integrated-game-validation).

### Memory checks

After changing game storage, graphics assets, or buffers:

1. Run Clean and Build.
2. Check SRAM and program memory usage in the build output and map file.
3. Inspect large globals and local arrays.
4. Include interrupt nesting when checking stack demand.
5. Record the build revision and measured usage in `testing.md`.

Link-time global usage alone does not establish the runtime stack peak.

## 7. Performance budget

| Operation | Scheduling rule |
| --- | --- |
| Poll both joysticks | At least 5 ms between polls. The LCD service callback also runs the foreground service during long transfers. |
| Advance the game | At most one step every 20 ms. Derive the countdown from elapsed time. |
| Draw a frame | Target a 40 ms interval during play. A result transition can trigger an earlier frame. |
| Advance audio | Timer3 runs at 12.5 kHz independently of drawing. |

Measure frame time and input gaps under load. The scheduling intervals alone do not establish a sustained frame rate.

For an example SPI rate of 8 Mbit/s:

```text
Full screen = 320 × 480 × 2 = 307,200 bytes
Minimum data transfer time = 307,200 × 8 / 8,000,000
                           = 307.2 ms

32 × 32 region = 32 × 32 × 2 = 2,048 bytes
Minimum data transfer time = 2,048 × 8 / 8,000,000
                           = 2.048 ms
```

These are calculated data-only times. Commands, software overhead, and the actual SPI rate increase the measured time.

Use full-screen fills mainly for scene changes. During play, update changed areas.

The renderer advances explosions and sparks from elapsed time. The rematch delay starts when the result banner becomes visible.

## 8. Changes to shared resources

Before changing a shared resource:

1. Check its current assignment.
2. Discuss the change with affected modules.
3. Update this document and `pinmap.h`.
4. Update the wiring diagram if a connection changes.
5. Rebuild and repeat the affected integration tests.
6. Include the result in the PR.

## References

See the [parts list and manufacturer links](hardware/README.md) for this assembly.

- [PIC24FJ64GA002 product page](https://www.microchip.com/en-us/product/pic24fj64ga002)
- [PIC24FJ64GA004 family data sheet, including PIC24FJ64GA002](https://ww1.microchip.com/downloads/en/DeviceDoc/39881e.pdf)
- [XC16 program-space variables](https://onlinedocs.microchip.com/oxy/GUID-C4E60FF5-3DAB-44F1-BA61-4BD962D8F469-en-US-2/GUID-E20F6DF2-EEDE-45E1-8165-C47886927D6A.html)
