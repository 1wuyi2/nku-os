# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
| :--- | :--- |
| 实验名称 | Lab6：进程调度 |
| 小组成员 | 2412771-谭锦睿、2413581-黄奕浩、2411302-王乐之 |
| 完成日期 | 待填写 |
| 实验分支 | `lab6` |
| 代码目录 | `code/` |
| 报告目录 | `report/` |

---

## 小组分工

| 成员 | 功能模块 | 拓展任务 | 测试与报告 |
| :--- | :--- | :--- | :--- |
| 2412771-谭锦睿 | 功能模块一：调度器框架准备、代码更新与理解；功能模块二：Round Robin 调度算法 | — | 调度框架分析、RR 算法实现与测试、相关思考题、对应实验报告及代码集成 |
| 2413581-黄奕浩 | 功能模块三：Stride Scheduling 调度算法 | Challenge 1：FCFS、MLFQ | Stride、FCFS、MLFQ 三种算法的实现、独立测试、性能分析、数学证明及对应实验报告 |
| 2411302-王乐之 | — | Challenge 1：SJF、SRTF、HRRN；Challenge 2：CFS（选做） | SJF、SRTF、HRRN、CFS 算法的设计、实现、独立测试、性能分析及对应实验报告 |
| 三人共同完成 | 实验整体逻辑分析、代码整合 | 不同调度算法的综合比较 | 编译运行、官方评分、回归测试及最终报告整理 |

各成员负责所分配任务的完整开发过程，包括知识学习、方案设计、代码实现、测试验证、问题分析及实际使用的 Prompt 记录。

### 任务完成情况

#### 基础实验

- [x] Function1：进程控制块调度字段初始化
- [x] Function1：时钟中断处理更新
- [x] Function1：调度框架理解及相关问题解答
- [x] Function2：Round Robin 调度算法实现与测试
- [x] Function3：Stride Scheduling 调度算法实现与测试

#### 拓展实验

- [x] Challenge 1：FCFS 调度算法实现与测试
- [x] Challenge 1：SJF 调度算法实现与测试
- [x] Challenge 1：SRTF 调度算法实现与测试
- [x] Challenge 1：HRRN 调度算法实现与测试
- [x] Challenge 1：MLFQ 调度算法实现与测试
- [x] Challenge 1：不同调度算法的定量性能比较
- [x] Challenge 2：CFS 调度算法实现与测试（选做）

#### 综合验收

- [x] 完成各功能模块及拓展算法的代码整合
- [x] 完成 RR 基础版本编译与 QEMU 运行验证
- [x] 完成最终整合版本编译与 QEMU 运行验证
- [ ] 完成前序实验功能兼容性验证
- [x] 完成官方评分测试
- [ ] 整理实验报告、测试结果及实际使用的 Prompt

实际使用的提示词统一记录于 `report/prompt.md`，实验截图及相关图表统一存放于 `report/figures/`。

---

# 一、实验目的

Lab6 在前序实验已经实现的物理内存管理、虚拟内存管理、异常中断、内核线程及用户进程管理的基础上，进一步完善进程调度机制，实现调度框架与具体调度算法的分离。

本次实验的主要目标如下：

1. 理解进程调度的基本原理及其在操作系统中的作用；
2. 理解调度类 `sched_class`、运行队列 `run_queue` 与进程控制块之间的关系；
3. 掌握进程唤醒、入队、出队、调度选择及上下文切换的完整过程；
4. 理解时钟中断、时间片与抢占式调度的实现机制；
5. 实现 Round Robin 调度算法，理解时间片轮转的特点；
6. 实现 Stride Scheduling 调度算法，理解优先级与 CPU 时间分配之间的关系；
7. 实现多种基本调度算法，并通过实验比较其调度行为与性能差异；
8. 理解公平性、响应时间、等待时间及调度开销等性能指标；
9. 探索 Linux CFS 调度算法的基本思想及其在 uCore 中的实现方式。

---

# 二、实验环境

## 2.1 系统与开发环境

| 项目 | 环境 |
| :--- | :--- |
| 主机环境 | Windows + WSL2 Ubuntu 24.04 |
| 开发工具 | Visual Studio Code |
| 目标架构 | RISC-V 64 |
| 本机 GCC | Ubuntu GCC 13.3.0 |
| RISC-V 交叉编译工具链 | SiFive GCC-Metal 10.2.0（`riscv64-unknown-elf-gcc`） |
| 虚拟机 | QEMU |
| 固件 | OpenSBI |
| 调试工具 | RISC-V GDB |
| 版本管理 | Git |
| 实验分支 | `lab6` |

## 2.2 AI 工具

| 成员 | AI 工具 | 主要用途 |
| :--- | :--- | :--- |
| 2412771-谭锦睿 | ChatGPT / Codex | 调度框架理解、RR 算法设计与实现、代码审查及系统集成 |
| 2413581-黄奕浩 | Codex | Stride、FCFS、MLFQ 算法设计、实现及测试辅助 |
| 2411302-王乐之 | Codex | SJF、SRTF、HRRN、CFS 算法设计、实现及测试辅助 |

相关提示词及实际使用记录见 `report/prompt.md`。

---

# 三、实验整体逻辑分析

## 3.1 Lab6 主要内容

本次实验主要包括三个基础功能模块和两个拓展任务。

```text
Lab6：进程调度
│
├── Function1：调度器框架准备、代码更新与理解
│   ├── alloc_proc() 调度字段初始化
│   ├── interrupt_handler() 时钟中断处理更新
│   └── 调度框架理解与分析
│
├── Function2：Round Robin
│   ├── 运行队列管理
│   ├── 进程选择
│   └── 时间片管理
│
├── Function3：Stride Scheduling
│   ├── 优先级与 stride 管理
│   ├── 斜堆运行队列
│   └── 比例份额调度
│
├── Challenge 1：其他基本调度算法
│   ├── FCFS
│   ├── SJF
│   ├── SRTF
│   ├── HRRN
│   ├── MLFQ
│   └── 调度算法性能比较
│
└── Challenge 2：CFS（选做）
    ├── 虚拟运行时间
    └── 公平调度机制
```

Function1 提供进程调度字段和时钟节拍基础。Function2 和 Function3 分别实现 RR 和 Stride，其余六种策略也通过统一调度接口接入框架。

## 3.2 与前序实验的联系

Lab2 提供 PCB、内核栈及用户页表所需的内存管理；Lab3 提供 Trap、时钟中断及现场保存恢复机制；Lab4 提供进程控制块、内核线程与上下文切换；Lab5 提供用户进程、系统调用和进程生命周期管理，并保留 COW 实现。Lab6 在这些机制上增加可替换的调度策略，而不是重新实现进程管理。

Lab5 直接扫描全局进程链表 `proc_list`，Lab6 则维护独立的就绪队列。前者负责全局进程管理，后者负责选择等待运行的进程。前序代码迁移已完成，COW 等功能的最终回归测试仍待集成后开展。

## 3.3 Lab6 调度框架与总体执行流程

`proc_struct` 保存调度对象的状态；`run_queue` 保存候选进程；`sched_class` 保存具体策略的函数指针。`schedule()` 组织选择过程，`proc_run()` 和 `switch_to()` 完成真正的切换。

```text
sched_init() → 初始化调度类及运行队列
proc_init() / do_fork() → wakeup_proc() → enqueue()
                                      ↓
                         schedule() → pick_next() → dequeue()
                                      ↓
                         proc_run() → switch_to()（若切换进程）
                                      ↓
                                  进程执行
                                      ↓
                时钟中断 / yield / wait / exit → 再次调度
```

时钟中断只负责传递节拍，具体算法决定是否设置 `need_resched`。用户态 Trap 返回前检查该标记；阻塞与退出则可直接进入 `schedule()`。详细调用关系见 4.1.5。

---

# 四、实验内容与实现

## 4.1 功能模块一：调度器框架准备、代码更新与理解

**负责人：2412771-谭锦睿**

### 4.1.1 任务要求

在保留前序实验代码的基础上，更新 `kern/process/proc.c` 中的 `alloc_proc()` 和 `kern/trap/trap.c` 中的 `interrupt_handler()`，使进程具备确定的调度初始状态，并将时钟节拍交给统一调度框架。结合 `sched.h`、`sched.c`、`init.c` 分析调度流程。

### 4.1.2 主要涉及知识

进程控制块、进程状态、双向链表、斜堆、函数指针、时钟中断与抢占式调度。核心设计思想是将调度策略与调度机制分离。

### 4.1.3 进程控制块调度字段初始化

实际补充代码如下：

```c
proc->rq = NULL;
list_init(&proc->run_link);
proc->time_slice = 0;
skew_heap_init(&proc->lab6_run_pool);
proc->lab6_stride = 0;
proc->lab6_priority = 1;
```

| 字段 | 初值及设计原因 |
| :--- | :--- |
| `rq` | NULL，新进程尚未关联运行队列 |
| `run_link` | 前驱和后继指向自身，表示独立链表节点 |
| `time_slice` | 0，由具体算法在入队时分配时间片 |
| `lab6_run_pool` | left、right、parent 均为 NULL，初始化斜堆节点 |
| `lab6_stride` | 0，初始累计 stride |
| `lab6_priority` | 1，提供有效非零默认优先级 |

链表节点嵌入 PCB，而不是另行分配节点。`list_init()` 将 `prev` 和 `next` 指向自身，因此可用 `list_empty(&proc->run_link)` 检查节点是否独立。上述代码只在 PCB 分配成功后执行，不提前入队；进程的其他资源由 `do_fork()` 准备，随后通过 `wakeup_proc()` 进入就绪状态。

### 4.1.4 时钟中断处理更新

```c
case IRQ_S_TIMER:
    clock_set_next_event();
    ticks++;
    if (current != NULL)
    {
        sched_class_proc_tick(current);
    }
    if (ticks % TICK_NUM == 0)
    {
        print_ticks();
    }
    break;
```

`clock_set_next_event()` 设置下一次时钟事件，`ticks++` 更新系统时钟。新增调用将节拍交给调度框架，并检查 `current` 是否有效。原有周期输出及其他异常、中断处理保持不变。

`sched.c` 中的节拍转发逻辑为：

```c
void sched_class_proc_tick(struct proc_struct *proc)
{
    if (proc != idleproc)
    {
        sched_class->proc_tick(rq, proc);
    }
    else
    {
        proc->need_resched = 1;
    }
}
```

普通进程由具体调度器计费，idleproc 由通用框架提出重新调度请求。中断处理函数不直接递减 RR 时间片，也不直接调用 `schedule()`，从而保持算法独立性。

### 4.1.5 调度框架理解与问题解答

#### （1）sched_class 结构体及函数指针分析

`kern/schedule/sched.h` 中的调度类提供五个基本操作和一个可选的唤醒抢占判断。

| 接口 | 作用及调用时机 |
| :--- | :--- |
| `init(rq)` | 在 sched_init 中初始化队列和算法状态 |
| `enqueue(rq, proc)` | 唤醒进程或重新调度当前可运行进程时入队 |
| `dequeue(rq, proc)` | 将被选中的进程移出等待队列 |
| `pick_next(rq)` | schedule 中选择下一进程，空队列返回 NULL |
| `proc_tick(rq, proc)` | 时钟中断时更新当前进程的调度状态 |
| `preempts(running, woken)`（可选） | 新进程入队后判断是否请求抢占，当前仅 SRTF 实现 |

调度类使用函数指针组织接口，使 `sched_class->pick_next(rq)` 可以调用 RR 的队首选择，也可以调用 Stride 的最小 stride 选择。通用框架不需要知道内部采用哪种数据结构，改变调度类指针即可改变策略。

#### （2）Lab5 与 Lab6 运行队列的区别

Lab5 实际使用全局 `proc_list` 扫描可运行进程，没有 Lab6 这种独立调度类运行队列。Lab6 的 `run_queue` 包含 `run_list`、`proc_num`、`max_time_slice` 和 `lab6_run_pool`。链表适合 RR 的 FIFO 操作；斜堆适合 Stride 的最小值选择，避免每次选择都扫描全部候选进程。

两种容器不要求同时使用。同一进程只有一个 `lab6_run_pool` 节点，不能同时加入多个斜堆。当前普通运行进程已被出队，但仍处于 `PROC_RUNNABLE`，因此该状态同时覆盖就绪和运行两种逻辑状态，需要结合 `current` 判断。RR 出队保留 `proc->rq`，该指针不能单独作为是否入队的依据。

#### （3）sched_init()、wakeup_proc() 和 schedule() 的变化

`sched_init()` 初始化 `timer_list`，选择 `default_sched_class`，令 `rq` 指向静态 `__rq`，设置时间片上限并调用 `sched_class->init(rq)`。Lab5 不需要绑定独立调度策略。

`wakeup_proc()` 除了设置 `PROC_RUNNABLE` 并清除 `wait_state`，还在进程不是 `current` 时调用 `sched_class_enqueue(proc)`。该包装接口排除 idleproc。已经可运行的进程不会重复入队；唤醒操作在本机关中断临界区中完成。

`Schedule` 的实际核心代码为：

```c
void schedule(void)
{
    bool intr_flag;
    local_intr_save(intr_flag);
    current->need_resched = 0;
    if (current->state == PROC_RUNNABLE)
        sched_class_enqueue(current);
    struct proc_struct *next = sched_class_pick_next();
    if (next != NULL)
        sched_class_dequeue(next);
    else
        next = idleproc;
    next->runs++;
    if (next != current)
        proc_run(next);
    local_intr_restore(intr_flag);
}
```

这里不再遍历 `proc_list`。当前进程仍可运行时重新入队，阻塞或退出时则不入队。`pick_next()` 和 `dequeue()` 分别负责选择和移除，若队列为空则由通用框架选择 idleproc。`next->runs++` 是被选中的次数，不一定代表发生切换，因为 `next` 可能等于 `current`。

#### （4）从内核启动到调度器初始化的过程

`kern/init/init.c` 中的初始化顺序为：

```text
kern_init()
  → 清零 BSS → cons_init() → print_kerninfo()
  → dtb_init() → pmm_init() → pic_init() → idt_init()
  → vmm_init() → sched_init() → proc_init()
  → clock_init() → intr_enable() → cpu_idle()
```

`sched_init()` 执行 `sched_class = &default_sched_class`，将 RR 的五个函数与通用框架绑定，随后初始化运行队列。它先于 `proc_init()` 执行，因为创建 initproc 时需要调用唤醒和入队接口。`proc_init()` 建立 idleproc 和 initproc；进入 `cpu_idle()` 后，由 idleproc 的调度请求触发首次调度，选择已经就绪的 initproc。

#### （5）时钟中断驱动进程调度的完整流程

```mermaid
flowchart TD
    A[用户进程运行] --> B[时钟中断 / 保存 TrapFrame]
    B --> C[trap / interrupt_handler]
    C --> D[设置下一时钟事件并更新 ticks]
    D --> E[sched_class_proc_tick / RR_proc_tick]
    E --> F{时间片耗尽?}
    F -- 是 --> G[设置 need_resched]
    F -- 否 --> H[返回 trap]
    G --> H
    H --> I{来自用户态且需要调度?}
    I -- 否 --> J[返回原执行流]
    I -- 是 --> K[schedule 清除调度请求]
    K --> L{当前进程仍可运行?}
    L -- 是 --> M[enqueue 当前进程]
    L -- 否 --> N[pick_next]
    M --> N
    N --> O{队列有候选进程?}
    O -- 是 --> P[dequeue 选中进程]
    O -- 否 --> Q[选择 idleproc]
    P --> R[增加 next 的 runs]
    Q --> R
    R --> S{next != current?}
    S -- 是 --> T[proc_run / switch_to]
    S -- 否 --> U[继续当前执行流]
    T --> V[恢复被选中进程的执行流]
```

图中省略了退出标记等非主线检查。`need_resched` 是重新调度请求，不是上下文切换本身。用户态 Trap 返回前，`trap()` 检查退出标记和 `need_resched`，必要时调用 `schedule()`；`proc_run()` 才负责切换当前进程及执行环境。内核态 Trap 返回路径不直接调度，因此当前实现不是完整的可抢占内核。idleproc 在 `cpu_idle()` 中检查调度请求；`yield()` 设置调度标记，`wait()` 和 `exit()` 则在相应路径直接调度。

#### （6）不同调度算法的添加与切换机制

新增算法时，实现五个基本接口并定义一个 `sched_class` 实例，在 `default_sched.h` 中声明并注册到 Makefile 的 `SCHED_CLASS_*` 映射。需要在唤醒时检查抢占的策略可额外提供 `preempts`。例如 `make SCHED=srtf` 选择最短剩余时间优先，省略参数时默认 RR。

### 4.1.6 测试与验证及 Prompt 设计

本模块的 Spec 先确定六个字段的初值、节拍转发条件及必须保留的前序逻辑，再按 `[PROMPT]`、`[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]` 四段组织实际提示词，限制 Codex 只修改 `proc.c` 和 `trap.c`。完整提示词见 `report/prompt.md`。

首次执行 `make` 时两个文件均成功编译，但链接报 `undefined reference to default_sched_class`。这是 RR 尚未实现造成的阶段性依赖，未添加临时调度类绕过，而是在 Function2 中完成正式实现。

后续专项测试通过真实 PCB 分配路径检查六个初值，并验证普通进程节拍、idleproc 调度请求和时钟抢占，均通过。测试方法和完整结果见 4.2.4。

---

## 4.2 功能模块二：Round Robin 调度算法

**负责人：2412771-谭锦睿**

### 4.2.1 任务要求

在 `kern/schedule/default_sched.c` 实现 RR 五个接口及 `default_sched_class`，维护运行队列、时间片与重新调度标记。保持通用框架和官方测试不变。

### 4.2.2 算法原理与设计思路

RR 按 FIFO 顺序选择就绪进程，每个进程获得有限的连续执行时间。进程耗尽时间片后，若仍可运行则重新进入队尾；若阻塞或退出则不重新入队。主动让出 CPU 的进程在重新入队时保留尚有效的剩余时间片。

例如 P1、P2、P3 持续就绪时，调度过程为：

```text
当前运行    等待队列
P1          P2 → P3
P2          P3 → P1
P3          P1 → P2
P1          P2 → P3
```

链表支持常数时间队尾插入、队首选择及已知节点删除，适合本实验单核 RR。

### 4.2.3 实现过程与关键代码

以下代码为根据已报告实现整理的核心片段，省略不影响说明的局部声明和格式细节。

**（1）RR_init()**

```c
list_init(&rq->run_list);
rq->proc_num = 0;
rq->max_time_slice = MAX_TIME_SLICE;
```

初始化空链表、队列计数和时间片上限。当前默认上限为 5 ticks。

**（2）RR_enqueue()**

```c
assert(list_empty(&proc->run_link));
list_add_before(&rq->run_list, &proc->run_link);
if (proc->time_slice == 0 || proc->time_slice > rq->max_time_slice)
    proc->time_slice = rq->max_time_slice;
proc->rq = rq;
rq->proc_num++;
```

运行队列采用循环双向链表，`run_list` 是哨兵节点。插入哨兵之前即插入队尾。断言避免重复入队；只有时间片为零或超过上限时才重新分配，正常剩余值予以保留。合法调用下时间片不会变为负数。

**（3）RR_dequeue()**

出队前检查节点非空、队列归属正确且计数大于零，然后执行：

```c
list_del_init(&proc->run_link);
rq->proc_num--;
```

`list_del_init()` 在断开节点的同时恢复其独立状态，便于后续再次入队。当前实现保留 `proc->rq` 和剩余时间片，队列成员身份以链表节点状态判断，而非仅以 `rq` 非空判断。

**（4）RR_pick_next()**

```c
list_entry_t *le = list_next(&rq->run_list);
if (le != &rq->run_list)
    return le2proc(le, run_link);
return NULL;
```

以上为等价核心逻辑：获取队首并通过 `le2proc` 从嵌入节点恢复 PCB 地址；空队列返回 NULL。该接口不修改链表和计数，真正出队由通用 `schedule()` 完成。

**（5）RR_proc_tick()**

```c
if (proc->time_slice > 0)
    proc->time_slice--;
if (proc->time_slice == 0)
    proc->need_resched = 1;
```

时间片耗尽时提出调度请求，不继续减为负数，也不主动清除其他原因已产生的请求。该函数不直接执行上下文切换，时间片补充由下一次入队负责。

**（6）注册调度类**

```c
struct sched_class default_sched_class = {
    .name = "RR_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = RR_pick_next,
    .proc_tick = RR_proc_tick,
};
```

通过外部链接的调度类实例接入 `sched_init()`。RR 本身不处理 idleproc 的选择和节拍特殊逻辑，这些由通用框架负责。

**Spec 与 Prompt 设计：** 先明确五个接口的输入、输出及状态不变量，再约束 FIFO 插入位置、时间片保留规则、选择与出队分离、计数一致性和边界处理。RELY 列出实际链表接口及 PCB 字段，GUARANTEE 固定函数签名与调度类符号，SPECIFICATION 逐项规定行为及验收方式。Codex 只修改 `default_sched.c`，没有修改官方测试或其他算法。完整实际提示词见 `report/prompt.md`。

### 4.2.4 测试与结果分析

**（1）初步运行与专项测试组织**

RR 实现后执行 `make clean`、`make -j4`，内核成功链接。QEMU 默认 hello 程序正常执行并回收，详见 6.1、6.2。

新增独立测试 `code/tools/test_rr.c` 和 `code/tools/test_rr.py`。前者用于接口检查和运行事件观测，后者创建临时源码副本、注入测试、生成 rrbench 用户程序、编译和运行 QEMU，等待 `RRTRACE DONE` 后解析结果并清理临时目录。正式调度器与官方评分文件保持不变。

```bash
cd code
python3 tools/test_rr.py
python3 tools/test_rr.py --quick
```

实际记录：完整测试 9/9 isolated runs passed，最终快速回归 3/3 isolated runs passed。完整测试包含 1、5、10 ticks 三种时间片，每种运行三次。

| 测试项目 | 结果 |
| :--- | :--- |
| Function1 六个字段实际初始化、时钟节拍接入 | PASS |
| RR 空队列初始化、单进程及 FIFO 选择 | PASS |
| 队首、队中、队尾删除及计数一致性 | PASS |
| 时间片分配、剩余值保留、超限处理 | PASS |
| 时间片递减、耗尽标记、1 tick 边界 | PASS |
| 真实时钟抢占、多进程轮转 | PASS |
| fork、yield、waitpid、exit 与状态回收 | PASS |
| 非法重复入队等断言测试 | SKIP（会终止共享测试内核） |

**（2）真实抢占与生命周期**

rrbench 创建三个 CPU 密集型子进程，核心计算循环不调用 yield 或其他系统调用。临时探针记录入队、出队、时钟节拍、抢占请求、真实进程切换和退出时刻。1 tick 配置下实际调度序列反复出现 `P3 → P4 → P5 → P3 → P4 → P5 ...`，表明不是仅靠主动让出实现轮转。三个子进程分别返回 10、11、12，父进程通过 waitpid 检查退出状态，九次实验均通过生命周期检查。

**（3）性能指标与实验数据**

响应时间为首次就绪至首次实际运行；等待时间为累计就绪队列停留时间；周转时间为首次就绪至退出；完成时间为最早子进程就绪至最后一个子进程退出。实际切换次数按 `proc_run()` 中 `prev != next` 统计，而非直接使用 runs。CPU ticks 为进程作为 current 时收到的时钟节拍数，含同步和系统调用等执行阶段，并不等同于纯计算时间。

原始运行记录如下（Jain 列根据已提供的三进程 CPU ticks 重新计算）：

| 时间片 | 轮次 | CPU ticks（P3/P4/P5） | Jain 指数 | 实际切换数 | 完成 ticks |
| ---: | ---: | :--- | ---: | ---: | ---: |

| 1 | 1 | 37 / 36 / 38 | 0.99951 | 118 | 111 |
| 1 | 2 | 41 / 41 / 37 | 0.99775 | 127 | 119 |
| 1 | 3 | 39 / 38 / 40 | 0.99956 | 124 | 117 |
| 5 | 1 | 43 / 37 / 36 | 0.99365 | 29 | 116 |
| 5 | 2 | 43 / 37 / 38 | 0.99557 | 29 | 118 |
| 5 | 3 | 44 / 39 / 38 | 0.99578 | 29 | 121 |
| 10 | 1 | 41 / 39 / 29 | 0.97955 | 17 | 109 |
| 10 | 2 | 39 / 39 / 29 | 0.98283 | 15 | 107 |
| 10 | 3 | 39 / 40 / 29 | 0.98132 | 17 | 108 |

Jain 指数定义为 J = (Σx_i)² / (n × Σx_i²)，其中 x_i 为各进程 CPU ticks。越接近 1 表示测得的 CPU 份额越均衡。此前汇报中的部分 Jain 数值与对应 ticks 不一致，源码分析确认脚本使用同一组统计值，因此本表依据已提供的整数 ticks 重算，而非声称重新运行测试。最终可用原始 CSV 再核对。

三次运行的平均性能数据如下，时间单位均为内核 tick：

| 时间片 | 平均响应 | 平均等待 | 平均周转 | 平均切换数 | 平均完成时间 | 平均 Jain（重算） |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1.000 | 75.778 | 114.333 | 123.000 | 115.667 | 0.99894 |
| 5 | 5.000 | 75.889 | 115.333 | 29.000 | 118.333 | 0.99500 |
| 10 | 10.000 | 63.444 | 99.444 | 16.333 | 108.000 | 0.98124 |

**（4）结果分析**

本次负载下，时间片从 1 增加至 10 ticks 时，平均响应时间由 1 增至 10 ticks，实际切换次数由 123 降至约 16.33，下降约 86.72%。短时间片使其他进程更快获得首次运行机会，却增加切换频率；长时间片降低潜在调度开销，但并不保证所有性能指标单调改善。

三个配置均未观察到饥饿。较长时间片下短测试窗口内完整轮转次数较少，末尾不完整时间片及执行量差异可能影响份额测量。Jain 指数只能说明此次有限负载下的 CPU 占用均衡程度，不能证明长期公平性。QEMU 宿主负载和探针也会影响测量，每组只有三轮，不作为严格性能基准；切换次数不等于切换耗时。

官方评分同时检查 RR 与 Stride 接口，结果见第 6.3 节。

### 4.2.5 相关问题与拓展思考

**（1）比较 Lab5 与 Lab6 的 schedule()**

Lab5 从全局进程链表中扫描下一可运行进程，Lab6 则通过 enqueue、pick_next 和 dequeue 组织独立运行队列。如果保留 Lab5 的扫描式选择，就会绕过 RR 的 FIFO 队列及 Stride 的优先选择策略，队列计数和成员关系也可能与实际运行状态不一致。因此需要改变 schedule 的内部选择机制，而非改变底层上下文切换接口。

**（2）RR 的优缺点及时间片影响**

RR 实现简单，对持续就绪的同等进程提供轮流运行机会，不需要预知运行时间，通常具有较好的交互响应能力。缺点是没有区分作业长度、紧急程度或权重，时间片过短会增加上下文切换次数，过长则趋近 FCFS 并延长其他进程等待首次运行的时间。实际数据见 4.2.4。

**（3）如何修改提示词以支持优先级 RR？**

可以在原四段式 Prompt 中补充：明确采用严格优先级队列、同优先级 FIFO 轮转；RELY 使用现有 PCB 优先级字段但说明其语义；GUARANTEE 保留五个接口；SPECIFICATION 要求高优先级就绪时提出抢占请求，同级进程按时间片轮转，明确优先级范围、时间片处理及老化机制，防止低优先级长期饥饿。测试应覆盖不同优先级、同级轮转、抢占、优先级变化与长期等待。若采用加权时间片而非严格优先级，也应另行明确其公平性目标。本项是设计思考，未实现。

**（4）是否支持多核调度？**

当前只有一个全局运行队列、一个 current 和一个调度类，关本机中断不能防止其他 CPU 并发访问，因此不支持完整多核调度。若扩展提示词，应要求每 CPU 的 current/idle 和运行队列或受锁保护的共享队列，定义锁与中断管理顺序，保证同一进程不会同时被多个 CPU 执行；明确 CPU 亲和性、负载均衡、迁移、跨核重新调度通知及每核时钟计费，并通过多核 QEMU 验证并发队列一致性与进程唯一运行。以上为拓展方案，不是当前实现成果。

---

## 4.3 功能模块三：Stride Scheduling 调度算法

**负责人：2413581-黄奕浩**

### 4.3.1 任务要求

在 `kern/schedule/default_sched_stride.c` 实现 stride 比较及五项调度接口，通过 `stride_sched_class` 接入框架，并用 `priority.c` 验证权重分配。

### 4.3.2 算法原理与数据结构

每次选择累计 stride 最小的进程，再给它加上步长 `max(1, BIG_STRIDE / priority)`，零优先级按 1 处理。优先级越高，步长越小，进程更容易再次成为最小值。例如两个持续就绪的进程权重为 1 和 2，若用 12 作为演示常数，步长分别为 12 和 6；两者从 0 开始，在累计值推进到 24 时，分别需要 2 次和 4 次选择。实际程序的同值顺序由斜堆决定。

### 4.3.3 实现过程与关键代码

| 接口 | 实现 |
| --- | --- |
| `proc_stride_comp_f()` | 对两个 32 位 stride 做无符号减法，用差值是否越过半圈判断顺序，向斜堆返回 -1、0 或 1 |
| `stride_init()` | 初始化空链表、空斜堆、计数、时间片上限和虚拟时钟 |
| `stride_enqueue()` / `stride_dequeue()` | 插入或删除斜堆节点，维护 `rq` 与 `proc_num`，出队后清空节点链接 |
| `stride_pick_next()` | 取堆根，并更新选中进程的 stride，随后由框架立即将该根出队 |
| `stride_proc_tick()` | 消耗剩余时间片，耗尽时设置 `need_resched` |

若睡眠进程保存的 stride 已跨过多个计数周期，仅凭 32 位值无法判断它落后多久。本实现给队列保存 64 位虚拟时钟 `stride_clock`，进程保存最近的基准 `stride_stamp`，重新入队时恢复键值并将过旧的值抬到当前时钟。堆内仍使用 32 位回绕比较。

### 4.3.4 算法数学分析

假设初始跨度不超过最大步长 `Pmax`。每轮以最小值 m 为起点，仅将选中项增加至多 `Pmax`，更新后所有项仍落在 `[m, m + Pmax]` 内，故新最大值与最小值之差仍不超过 `Pmax`。新进程或唤醒进程入队时把落后的键抬到当前基准，以保持键值窗口。32 位模数为 2³²，差值须严格小于半圈才能唯一确定先后，因而取 `BIG_STRIDE = 2³¹ − 1`。

设两个持续就绪的进程被选中次数为 n₁、n₂，步长为 d₁、d₂。两者累计值之差有界，因此随着运行时间增加，n₁d₁ 和 n₂d₂ 的相对差趋近于零，选择次数之比趋近 d₂/d₁。步长近似与权重成反比，所以选择次数近似与权重成正比。进程每次均使用完整等长时间片时，CPU 时间比例也同样成立。整数除法、主动让出与进程到达时间都会影响短期结果。

### 4.3.5 测试与结果分析

`python3 tools/test_schedulers.py stride` 在 QEMU 中检查空堆、任意节点出队、时间片耗尽、溢出、休眠基准和权重边界。权重 1 到 5 在 1500 次选择中分别获得 100、200、300、400、500 次。随后运行真实 `priority.c`，一次实测的五组循环计数为 324000、500000、656000、836000、1020000。循环计数随优先级增加，具体值受进程到达、退出及 QEMU 执行速度影响。

### 4.3.6 Spec 与 Prompt 设计

把五个接口的签名、队列一致性、回绕比较和步长边界写进 Spec。验收分别使用确定性选择次数和实际用户程序计数，提示词见 `report/prompt.md`。

---

## 4.4 Challenge 1：其他基本调度算法

在现有 `sched_class` 调度框架基础上，进一步实现 FCFS、SJF、SRTF、HRRN 和 MLFQ 五种调度算法。

各算法均需完成独立实现与实际测试，并在统一实验条件下进行横向性能比较。

### 4.4.1 拓展算法整体设计

FCFS 与 MLFQ 复用调度类的五项接口、PCB 的 `run_link` 和运行队列的 `proc_num`。MLFQ 增加级别、提升代数和运行节拍计数。构建时通过 `SCHED=rr|stride|fcfs|mlfq|sjf|srtf|hrrn|cfs` 选择实现，默认运行 RR。专项测试入口统一为 `code/tools/test_schedulers.py`，在临时副本中编译各策略并通过 QEMU 执行。

### 4.4.2 FCFS（先来先服务）

**负责人：2413581-黄奕浩**

#### （1）算法原理与设计思路

进程就绪时按到达顺序入队。CPU 按队首顺序服务，正在运行的进程退出、阻塞或主动让出后才由框架选择下一项。长作业先到时，后到的短作业会一起等待，形成护航效应。

#### （2）实现过程与关键代码

`fcfs_enqueue()` 将节点插到队尾，`fcfs_pick_next()` 返回队首，`fcfs_dequeue()` 解除链表节点并清空归属。时钟节拍接口不请求抢占。

#### （3）测试与结果分析

`python3 tools/test_schedulers.py fcfs` 检查乱序 PID 的入队顺序、空队列和跨多个节拍的非抢占行为，并在 QEMU 中运行用户进程创建、计算、退出和回收用例。混合负载对比见 4.4.7。

---

### 4.4.3 SJF（短作业优先）

**负责人：2411302-王乐之**

#### （1）算法原理与设计思路

SJF 在发生调度时选择预计 CPU 服务时间最短的就绪进程。进程运行后，即使有更短的作业到达，也会继续执行到退出、阻塞或主动让出。多个作业同时就绪且估计准确时，短作业先完成能降低平均等待时间。

#### （2）实现过程与关键代码

实验用 `fork_estimated(ticks)` 传递提示值。系统调用 254 经 `do_fork_estimated()` 在 `wakeup_proc()` 之前写入子进程的 `service_ticks` 和 `remaining_ticks`，因此首次选择时已经有估计值。普通 `fork()` 和零提示都沿用 `alloc_proc()` 的默认值 `MAX_TIME_SLICE`（本次为 5）。提示与权重相互独立，内核不提前知道真实运行时长。未提供提示且估计相同时，SJF 按 FIFO 执行。

`kern/schedule/default_sched_jobs.c` 中的 `insert_job()` 从队首开始扫描，遇到第一个预计时长严格更大的进程就在它前面插入。等长作业保持入队顺序。入队最坏 O(n)，取队首与出队均为 O(1)。`sjf_tick()` 不提出抢占请求。

#### （3）测试与结果分析

运行 `python3 tools/test_schedulers.py sjf`。队列断言验证了等长 FIFO、空队列和更短作业到达后不抢占。服务量为 24、2、6 的 A、B、C 同时到达时，执行顺序为 B → C → A，等待时间分别为 0、2、8，平均 3.33 tick。改为第 0、1、2 tick 到达后，A 已占有 CPU，B 和 C 分别等了 23、24 tick，平均等待升至 15.67 tick。前一种情况下若每次选择前都有更短的作业到达，A 可能持续推迟。

---

### 4.4.4 SRTF（最短剩余时间优先）

**负责人：2411302-王乐之**

#### （1）算法原理与设计思路

SRTF 比较进程尚需的 CPU 时间。一个预计耗时 8 tick、已执行 6 tick 的任务只剩 2 tick，新到的 3 tick 作业应排在它后面。只有新任务的剩余时间严格更短时才请求抢占，平局时当前进程继续执行。

#### （2）实现过程与关键代码

队列按 `remaining_ticks` 递增排序。时钟节拍只扣减运行进程的余额，被抢占后重新入队保留余额。提示耗尽时进程可能尚未结束，实验重新给予原估计量并与队首比较，避免无符号下溢或长期以零占据队首。这种处理会在估计过小时产生额外误差。

`wakeup_proc()` 将新进程入队后调用可选的 `preempts(running, woken)`。SRTF 的条件为 `woken->remaining_ticks < running->remaining_ticks`。满足条件时仅设置 `current->need_resched`，由 Trap 返回用户态前执行 `schedule()`。在内核中唤醒进程时不会直接切换栈。

#### （3）测试与结果分析

运行 `python3 tools/test_schedulers.py srtf`，等长不抢占、短任务抢占、恢复余额和估计耗尽检查全部通过。陆续到达时，A 执行 [0,1)，B 执行 [1,3)，C 执行 [3,9)，A 再执行 [9,32)。平均响应为 1/3 tick，平均等待为 3 tick。相较同负载的 SJF，三项作业合计少等 38 tick，多一次进程切换。此模型没有扣除切换本身的耗时。

---

### 4.4.5 HRRN（高响应比优先）

**负责人：2411302-王乐之**

#### （1）算法原理与设计思路

HRRN 在调度点选择响应比 R = (W + S) / S = 1 + W / S 最高的进程。W 是本轮就绪等待时间，S 是预计服务时间。等待相同时偏向短作业，长作业可通过累计等待提高排名。运行中的进程不受时钟抢占。

#### （2）实现过程与关键代码

每个非空闲 tick 将 `rq->service_clock` 增加 1。入队时把时钟写入 `ready_since`，重入队时重新计时，因此不会把睡眠时间计为等待。响应比随时间变化，入队只追加到队尾，选择时扫描全部就绪进程，复杂度为 O(n)。比较使用 `(__uint128_t)W_a * S_b > (__uint128_t)W_b * S_a`，保留分数差异并容纳 64 位等待值与 32 位服务值的乘积。相等时保留先入队者。

#### （3）测试与结果分析

运行 `python3 tools/test_schedulers.py hrrn`。服务量为 8 的长作业等了 3 tick，服务量为 2 的短作业等了 1 tick，短作业以 1.5 胜过 1.375。短作业运行后重新入队，再等 1 tick，此时长作业已等 11 tick，以 2.375 胜过 1.5。这个例子展示了等待对长作业的补偿。若 CPU 一直由不让出的任务占用，就没有新的选择机会，因此 HRRN 不能保证等待上界。

---

### 4.4.6 MLFQ（多级反馈队列）

**负责人：2413581-黄奕浩**

#### （1）算法原理与设计思路

采用三级队列，分别使用 5、10、20 个节拍。新进程从最高级开始，同级按 FIFO 轮转。耗尽配额后降一级，在最低级继续轮转；阻塞和主动让出保留已消耗的配额。低级进程运行时若有更高一级就绪，在下一时钟节拍请求重新调度。

#### （2）实现过程与关键代码

运行队列使用一条按级别排序的链表，同级节点按入队顺序排列。入队最坏 O(n)，选择队首、出队为 O(1)。每累计 100 个非空闲节拍，将运行和就绪进程提升到最高级并补足时间片。睡眠进程重新入队时依据提升代数补做升级。

#### （3）测试与结果分析

`python3 tools/test_schedulers.py mlfq` 验证同级 FIFO、时间片耗尽降级、高级进程到达后的抢占、周期提升，以及睡眠跨越提升周期后的重新入队。QEMU 中的用户进程创建、计算、退出和回收用例也通过。

---

### 4.4.7 不同调度算法的综合性能比较

**负责人：三人共同完成**

#### （1）统一测试方案

在 `code/` 下运行 `python3 tools/test_schedulers.py all`。脚本为每种策略创建单独的源码副本，在 QEMU 启动阶段调用实际调度类，再运行用户程序。内核模型中 A、B、C 的服务量为 24、2、6 tick，分两组到达，分别是 (0,1,2) 和 (0,0,0)。估计值等于服务量，Stride 和 CFS 使用 1、2、3 的权重。到达事件在该 tick 选取进程前处理。真实用户负载另行检查创建、计算、退出、等待和内存回收。

#### （2）性能评价指标

响应时间为首次运行时刻减到达时刻，周转时间为完成时刻减到达时刻，等待时间为周转时间减服务量。下表中的时间列均为三个进程的总和，单位为 tick，除以 3 得平均值。切换只计不同进程之间的交接，不含首次派发。模型不计调度器自身耗时。持续竞争的权重测试见 4.5.3，原始数据见[本次日志](lab6-wlz-schedulers.log)。

#### （3）实验结果与定量分析

| 策略 | 陆续响应 | 陆续周转 | 陆续等待 | 陆续切换 | 同时响应 | 同时周转 | 同时等待 | 同时切换 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| RR | 9 | 54 | 22 | 5 | 12 | 57 | 25 | 5 |
| Stride | 12 | 54 | 22 | 4 | 12 | 52 | 20 | 4 |
| FCFS | 47 | 79 | 47 | 2 | 50 | 82 | 50 | 2 |
| SJF | 47 | 79 | 47 | 2 | 10 | 42 | 10 | 2 |
| SRTF | 1 | 41 | 9 | 3 | 10 | 42 | 10 | 2 |
| HRRN | 47 | 79 | 47 | 2 | 50 | 82 | 50 | 2 |
| MLFQ | 9 | 59 | 27 | 5 | 12 | 62 | 30 | 5 |
| CFS | 2 | 46 | 14 | 7 | 3 | 47 | 15 | 7 |

同时到达时，SJF 和 SRTF 都先执行短任务，等待总和比 FCFS 少 40 tick。HRRN 的初始等待全为零，按 FIFO 先选 A。陆续到达时，SJF 与 HRRN 都无法抢占 A。SRTF 在第 1 tick 切走 A，短作业的提前完成抵消了 A 重新排队产生的等待。CFS 在两组实验中均切换 7 次，换来了较低的首次响应时间。

#### （4）算法优缺点及适用场景

FCFS 适合强调到达顺序、任务长度接近的批处理。SJF 和 SRTF 适合能估计服务时间的任务，后者更能应对短作业陆续到达。HRRN 用等待时间补偿长任务，代价是选择时扫描整个队列。RR 对任务时长没有要求，MLFQ 根据历史运行表现分级，适合同时存在短交互和持续计算的负载。Stride 与 CFS 适用于需要按权重分配 CPU 的场景。单次混合负载不能代表所有任务分布，特别是这里假设时长估计准确。

相关提示词见 `report/prompt.md`。

---

## 4.5 Challenge 2：CFS 调度算法（选做）

**负责人：2411302-王乐之**

### 4.5.1 算法原理

经典 CFS 用虚拟运行时间表示任务已经获得的 CPU 服务，优先选择虚拟时间最小者。权重越大，同样运行一个 tick 带来的虚拟时间增量越小，因此任务可以获得更多实际 CPU 时间。本文采用 [Linux 内核文档中的经典 CFS 模型](https://docs.kernel.org/scheduler/sched-design-CFS.html) 作为参照。

### 4.5.2 设计思路与实现过程

`cfs_enqueue()` 用 `min_vruntime` 作为入队下限，再按 `vruntime` 升序插入双向链表，平局时新入队者排在后面。阻塞进程不因长时间离开队列而获得大量补偿。每个 tick 执行以下计费和抢占判断。

```c
uint32_t weight = proc->lab6_priority ? proc->lab6_priority : 1;
proc->vruntime += (1ULL << 32) / weight;
struct proc_struct *next = jobs_first(rq);
uint64_t floor = proc->vruntime;
if (next != NULL && next->vruntime <= floor)
{
    floor = next->vruntime;
    proc->need_resched = 1;
}
if (floor > rq->min_vruntime)
    rq->min_vruntime = floor;
```

取 2³² 为定点比例因子，让所有非零 32 位权重都能产生正增量。若队列为空，当前进程继续执行。若队首已落后或追平，下一次调度会让它先运行。运行进程与队首的较小值用于推进队列下限。

经典 CFS 使用按虚拟时间排序的红黑树。实验选择有序链表，入队最坏 O(n)，取最小值、出队和单次计费为 O(1)。本实现只按单核时钟节拍计费，未实现亚节拍计费、调度组和多核均衡。主动让出且运行不足一个节拍时，计费精度有限。极端权重下整数除法存在舍入误差，长时间运行还需考虑 64 位计数器回绕。

### 4.5.3 测试与结果分析

运行 `python3 tools/test_schedulers.py cfs`，分别检查持续竞争、睡眠后唤醒、混合长短任务和真实用户程序。下表的前两行来自 QEMU 内核中对调度类接口的定长测试，最后一行来自用户程序 `priority.c` 的循环计数。

| 有效权重 | 1 | 2 | 3 | 4 | 5 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1500 tick 的目标份额 | 100 | 200 | 300 | 400 | 500 |
| CFS 实际分配的 tick | 100 | 200 | 300 | 400 | 500 |
| 用户态循环次数 | 336000 | 640000 | 952000 | 1256000 | 1620000 |

第一个任务传入零权重，验证默认权重为 1。持续竞争时每个任务得到的 tick 除以权重均为 100。用户态最高权重任务约为最低权重任务的 4.82 倍。循环计数还受启动时刻、模拟器运行速度和检查时间间隔影响，不能直接当作 tick。

唤醒测试让一个任务独占 CPU 20 tick，期间没有请求切换。睡眠任务重新入队后，其过旧的虚拟时间被提升到队列下限。再过一个 tick，运行任务请求调度，唤醒者获选。该测试由内核直接操作就绪队列来模拟阻塞与唤醒。

### 4.5.4 CFS 与 Stride 的比较

两者都让权重较大的任务以较小的步长增加排序值，但计费时机不同。仓库中的 Stride 在选中斜堆根时按权重增加一次步长，之后按时间片运行。CFS 对每个实际运行的 tick 收费。例如一个任务只用完 5 tick 配额中的 1 tick 就阻塞，Stride 已记一次选择，CFS 只记 1 tick。若任务经常提前让出，两者的长期分配就可能不同。

本次 Stride 的 1500 次选择和 CFS 的 1500 个 tick 都得到 100、200、300、400、500 的分布。陆续到达的混合负载中，CFS 比 Stride 少等待 8 tick，多切换 3 次。这里的选择次数、执行节拍和用户循环次数分别衡量不同的量，原始输出见[八种策略测试日志](lab6-wlz-schedulers.log)。

相关提示词见 `report/prompt.md`。

---

# 五、关键知识理解

## 5.1 调度机制与调度策略的分离

操作系统理论中的调度策略决定谁运行、运行多久，调度机制负责实现这一决定。本实验通过 sched_class 函数指针将具体算法与 schedule 分离，底层进程切换机制仍然复用 Lab4、Lab5 的实现。这种结构降低了新增算法对公共代码的影响。

## 5.2 从时钟中断到进程切换

时钟中断提供周期性控制机会，调度器更新时间片并提出 need_resched 请求，通用框架在合法调度点选择进程，proc_run 和 switch_to 完成切换。TrapFrame 保存被中断的执行现场，而 context 用于内核执行流切换。进入内核不一定发生进程切换，提出调度请求也不一定切换到不同进程。

## 5.3 调度目标与性能权衡

理论上的响应时间、等待时间、周转时间、公平性和调度开销在 RR 实验中具有对应的可测指标。短时间片改善首次响应但提高切换频率，长时间片降低切换次数。不同算法的综合比较需在相同负载和统计口径下开展，不能用不同专项测试的数值直接排名。

## 5.4 实验知识与操作系统理论的联系

| OS 理论知识 | 本实验对应及差异 |
| :--- | :--- |
| 进程状态与就绪队列 | PROC_RUNNABLE 同时覆盖运行与就绪，实际运行由 current 区分 |
| 抢占式调度 | 时钟节拍驱动用户态返回前的调度，不等于完整内核抢占 |
| CPU 调度性能 | 使用 tick 和实际切换次数近似观测，精度有限 |
| 调度器可扩展性 | 函数指针实现统一接口，不需要为每种策略重写进程切换 |

课程中重要但当前基础版本尚未完整体现的知识包括多核负载均衡、CPU 亲和性、实时任务截止期调度、优先级反转与优先级继承，以及更完整的 I/O 阻塞和内核抢占机制。

---

# 六、测试与验证

## 6.1 编译验证

RR 基础版本执行：

```bash
cd code
make clean
make -j4
```

编译链接成功，生成 `bin/kernel`（约 1.1 MB）及 `bin/ucore.img`（约 778 KB）。既有警告包括 `kmalloc.c` 向 kva2page 传入整数地址及 `user/testbss.c` 的预期越界测试访问，未引入新的警告。本次使用 riscv64-unknown-elf-gcc 13.2.0 编译八种策略，均成功链接。

## 6.2 QEMU 运行验证

```bash
timeout 15s make qemu
```

实际关键输出：

```text
sched class: RR_scheduler
++ setup timer interrupts
kernel_execve: pid = 2, name = "hello".
Hello world!!.
I am process 2.
hello pass.
all user-mode processes have quit.
init check memory pass.
Welcome to the kernel debug monitor!!
```

系统进入内核监视器后由 timeout 终止，返回 124。此时 hello 与内存检查已经通过，监视器重复输出 K> 不代表内核故障。RR 的真实多进程抢占与性能数据见 4.2.4。

## 6.3 官方评分测试

```bash
make grade
```

在 WSL 中运行 `make grade SCHED=stride GDB=gdb-multiarch`，RR 接口、Stride 接口、priority 与内核输出检查均通过，总分 60/60。

![Lab6 官方评分 60/60](figures/lab6-grade.png)

## 6.4 前序功能与拓展算法兼容性验证

hello 和 RR 专项的 fork、yield、waitpid、exit 及进程回收检查均已通过。Stride、FCFS 和 MLFQ 分别通过了 QEMU 用户负载，验证了各策略下的 fork、用户计算、exit、waitpid 与退出码回收。

![Stride、FCFS 和 MLFQ 专项测试通过](figures/lab6-schedulers.png)

本次整合在 WSL 中使用 QEMU 4.1.1。以下命令在 `code/` 下执行，第一行按本机安装目录调整。

```bash
export PATH="$HOME/.local/opt/qemu-4.1.1/bin:$PATH"
python3 tools/test_schedulers.py all
python3 tools/test_rr.py
make grade SCHED=stride GDB=gdb-multiarch
```

- [调度器专项测试](lab6-wlz-schedulers.log)覆盖八种策略。用户负载按编号 0、1、2 创建子进程，提示量依次为 24、2、6。SJF 下父进程先打印等待标记，然后子进程按 1、2、0 启动。SRTF 下 1 号子进程在等待标记前已经运行，随后是 2、0。所有策略均核对退出码，并要求出现 `init check memory pass`。
- [RR 完整回归](lab6-wlz-rr.log)通过 9/9，[官方评分](lab6-wlz-grade.log)为 60/60。官方测试验证基础模块，四种新增算法由专项测试验证。
- 默认 RR 下单独构建并启动 `hello`、`yield`、`exit`、`forktest` 和 `waitkill`，均观察到对应成功标记和内存检查通过。未据此推断完整 Lab5 回归结果。

## 6.5 实验问题与解决过程

| 问题 | 定位与处理 | 验证结果 |
| :--- | :--- | :--- |
| QEMU 8.2.2 启动后仅输出 OpenSBI | 沿用 Lab5 已验证的 QEMU 4.1.1，保持评分脚本不变 | 进入内核，官方评分 60/60 |
| Function1 编译后链接失败 | default_sched_class 尚未定义；完成 Function2 正式调度类，不修改评分或添加占位类 | 重编译成功 |
| QEMU 超时并重复打印 K> | 用户程序结束后进入监视器；依据真实成功标记判断运行结果 | hello 与内存检查通过 |
| 公平性汇报数值与 CPU ticks 不一致 | 核查脚本统计口径一致；按已记录 ticks 重算 Jain，原始 CSV 待复核 | 重算结果见 4.2.4 |
| 调度专项测试的用户负载编译失败 | 用户态构建的头文件路径中没有内核 `assert.h`，改用用户库的 `panic()` 并显式检查 fork、waitpid 及退出码 | 三种策略的 QEMU 用户负载均通过 |
| 官方评分在 100 tick 结束，`priority.c` 尚未回收子进程 | 评分构建移除 `DEBUG_GRADE`，保留原评分脚本的内核监视器断点，在子进程回收后检查输出 | RR、Stride、priority 和内核输出检查均通过，60/60 |

---

# 七、实验结果

## 7.1 功能完成情况

| 实验内容 | 负责人 | 完成情况 | 验证结果 |
| :--- | :--- | :---: | :---: |
| Function1：调度框架 | 谭锦睿 | 已完成 | 专项通过 |
| Function2：Round Robin | 谭锦睿 | 已完成 | 专项通过 |
| Function3：Stride Scheduling | 黄奕浩 | 已实现 | 专项测试、priority.c、官方评分通过 |
| Challenge 1：FCFS | 黄奕浩 | 已实现 | 专项测试、QEMU 用户负载通过 |
| Challenge 1：SJF | 王乐之 | 已完成 | 专项测试、QEMU 用户负载通过 |
| Challenge 1：SRTF | 王乐之 | 已完成 | 专项测试、QEMU 用户负载通过 |
| Challenge 1：HRRN | 王乐之 | 已完成 | 专项测试、QEMU 用户负载通过 |
| Challenge 1：MLFQ | 黄奕浩 | 已实现 | 专项测试、QEMU 用户负载通过 |
| Challenge 1：综合性能比较 | 三人共同完成 | 已完成 | 八种策略、两种到达场景见 4.4.7 |
| Challenge 2：CFS（选做） | 王乐之 | 已完成 | 专项测试、QEMU 用户负载通过 |

## 7.2 综合实验结果

| 验收内容 | 实验结果 |
| :--- | :--- |
| 内核与用户程序编译 | 八种调度策略均编译通过 |
| QEMU 运行 | hello 与 RR 专项通过 |
| RR 调度测试 | 完整 9/9，快速回归 3/3 |
| Stride 调度测试 | 专项与 `priority.c` 均通过 |
| FCFS、MLFQ 切换与运行 | 两种策略的专项用例与 QEMU 用户负载均通过 |
| 前序实验功能回归测试 | hello、yield、exit、forktest、waitkill 通过，未跑完整 Lab5 套件 |
| 官方评分 | 60/60，见第 6.3 节 |

---

# 八、实验总结

本次完成了 Lab6 调度框架及八种调度策略的整合与对比。通过初始化 PCB 调度字段和接入时钟节拍，建立了从时钟中断、调度请求到进程选择及切换的完整链路。RR 的五个接口维护 FIFO 顺序、队列计数和剩余时间片，能够复用已有进程管理与上下文切换机制。

RR 专项测试比较了三种时间片配置，展示了响应速度与切换频率的权衡。Stride 的固定节拍试验验证了权重比例，`priority.c` 的循环计数也随优先级递增。统一混合负载中，FCFS 切换较少，短作业的响应时间受先到长作业影响。MLFQ 能通过分级和周期提升在不同类型的进程之间分配执行机会。

对长短作业的两组试验表明，到达顺序会影响选择策略的收益。SJF 与 SRTF 在同时到达时表现相同，陆续到达时抢占才带来明显差异。HRRN 的作用在等待积累后才能显现。简化 CFS 在持续竞争中按权重分配时间，在混合负载中则需要更频繁地切换进程。
