# EE 2361 module submission template

1. Copy the **library** section into `Submission/Documentation/<Module>.md`.
2. Append the **contribution** section to `Submission/Documentation/Contributions.md`.
3. Replace every bracketed prompt. Repeat rows as needed and use links relative to the finished document.

Keep this blank template outside the ZIP.

<details>
<summary>Group checklist before submitting the ZIP</summary>

- Include all project .c and .h files. Keep example entry points out of the game build.
- Check comments, dependencies, links and example builds after extracting the ZIP.
- Confirm at least five public functions and a novel hardware or software component across the project.
- Match every public declaration to an API entry and an advanced example call.
- Include the PowerPoint used in the demo, the demonstration video and the completed documentation.
- Identify individual contributions, AI use and sources. Remove unused prompts before submission.

</details>

---

# [Library name]

[Explain what the library controls, what it does and how another application can use it.]

## Hardware

| Device | Manufacturer and part number | Supply and connections | Data sheet or product link |
| --- | --- | --- | --- |
| [Device and quantity] | [Manufacturer, model or kit ID] | [Voltage, pins and signal directions] | [Source title and URL] |

[Describe required passive components, external connections and any shared pins. For a software-only module, identify its inputs and hardware dependencies.]

## Setup and reuse

- **Build** — [Target, toolchain, source files, headers, include paths and required options.]
- **Resources** — [Clock, peripherals, interrupts, memory and timing constraints.]
- **Initialization** — [Call order, required configuration and how to detect failure.]
- **Porting** — [Settings a new application can change and constraints it must preserve.]

## Program flow

1. [Describe the initial state and how inputs enter the module.]
2. [Explain how the main algorithm updates state, including any callback or interrupt.]
3. [Identify the output, timing, error handling and reset behavior.]

## Public API

<!-- Copy each signature from its header. Include every public function and label conditional APIs. -->
| C signature | Purpose | Arguments | Return value and side effects |
| --- | --- | --- | --- |
| `[Return type, function name and parameters]` | [When to call it] | [Each parameter, direction, units, valid range or none] | [Result or void, output parameters, state changes and failure cases] |

## Basic usage

**Source** — [Relative link to the smallest runnable example.]

[Give the minimum wiring, build and run steps. Identify the entry point and required dependencies.]

```c
/* Replace with the minimum setup and call sequence. */
```

**Expected result** — [What to observe and how to distinguish success from failure.]

## Advanced usage

**Source** — [Relative links to the full example, integrated application and any supplemental checks.]

[Explain how to run the example, exercise all features and reproduce the expected results. Include any separate host-only checks.]

| Function or feature | File and call site | Input or action | Expected result |
| --- | --- | --- | --- |
| [Public function or feature] | [File and caller] | [Trigger or test input] | [Observable output or state] |

**Limits** — [Known limitations and which results were observed on hardware, simulated or calculated.]

---

**Contribution section** · Copy from the module heading below.

## [Module name] — [Contributor name or names]

### Independently written code

[Identify each contributor, the files and functions they wrote independently, and the behavior they implemented. Separate original code from later AI revisions.]

### AI-assisted implementation and revisions

[Name each tool and the specific functions, algorithms or revisions it assisted with. Explain what made the advanced work more complex than a regular lab. State if no AI was used.]

[Disclose assistance with examples, tests, figures, documentation, formatting and comments as applicable. Distinguish generated material from physical assembly and measurements.]

### Prior work and original improvements

[Summarize the search for similar PIC24 or other implementations. Describe what already existed, what was reused or adapted, and what the team added or improved.]

### Verification and individual contributions

[State who designed, assembled, tested or reviewed each part. Identify the checks performed, their results and any remaining limitations.]

### References

- [Author or organization, title, URL and specific use. Identify borrowed code or assets, mark direct quotations and describe modifications.]
