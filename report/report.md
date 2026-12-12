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
- [ ] Function3：Stride Scheduling 调度算法实现与测试

#### 拓展实验

- [ ] Challenge 1：FCFS 调度算法实现与测试
- [ ] Challenge 1：SJF 调度算法实现与测试
- [ ] Challenge 1：SRTF 调度算法实现与测试
- [ ] Challenge 1：HRRN 调度算法实现与测试
- [ ] Challenge 1：MLFQ 调度算法实现与测试
- [ ] Challenge 1：不同调度算法的定量性能比较
- [ ] Challenge 2：CFS 调度算法实现与测试（选做）

#### 综合验收

- [ ] 完成各功能模块及拓展算法的代码整合
- [x] 完成 RR 基础版本编译与 QEMU 运行验证
- [ ] 完成最终整合版本编译与 QEMU 运行验证
- [ ] 完成前序实验功能兼容性验证
- [ ] 完成官方评分测试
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
| 2413581-黄奕浩 | 待填写 | Stride、FCFS、MLFQ 算法设计、实现及测试辅助 |
| 2411302-王乐之 | 待填写 | SJF、SRTF、HRRN、CFS 算法设计、实现及测试辅助 |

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

Function1 提供进程调度字段和时钟节拍基础；Function2 与 Function3 分别实现统一接口下的两种调度策略，两者没有直接的算法调用依赖。拓展算法同样复用该框架。当前已完成 Function1 和 RR，其他算法待各负责人补充。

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

`kern/schedule/sched.h` 中的调度类提供五个操作：

| 接口 | 作用及调用时机 |
| :--- | :--- |
| `init(rq)` | 在 sched_init 中初始化队列和算法状态 |
| `enqueue(rq, proc)` | 唤醒进程或重新调度当前可运行进程时入队 |
| `dequeue(rq, proc)` | 将被选中的进程移出等待队列 |
| `pick_next(rq)` | schedule 中选择下一进程，空队列返回 NULL |
| `proc_tick(rq, proc)` | 时钟中断时更新当前进程的调度状态 |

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

新增算法时，实现五个接口并定义一个 `sched_class` 实例，在头文件提供必要声明，再修改 `sched_init()` 选择该实例。例如 Stride 实现后可将 `&default_sched_class` 改为 `&stride_sched_class`，重新编译运行。对于 FCFS 等可直接复用现有链表的算法，无需重写通用调度流程；SJF、SRTF、HRRN 或 MLFQ 可能需要增加算法特有字段。具体扩展由后续实际需求决定。当前尚未新增唤醒钩子或编译参数选择机制。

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

完整官方 `make grade` 尚未执行，因为官方测试还引用未实现的 Stride 调度类。最终评分将在小组整合后补充，不以专项测试替代官方成绩。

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

实现基于优先级的 Stride Scheduling 调度算法，使用斜堆管理可运行进程，并验证不同优先级进程的 CPU 时间分配情况。

主要实现文件：

```text
kern/schedule/default_sched_stride.c
kern/schedule/sched.c
```

相关数据结构及测试程序：

```text
libs/skew_heap.h
kern/process/proc.h
user/priority.c
```

### 4.3.2 算法原理与数据结构

分析 Stride 调度算法的基本思想，包括：

- Priority、Pass 与累计 stride 的关系；
- 最小 stride 进程选择机制；
- 进程优先级与 CPU 时间分配；
- 斜堆的组织方式与作用；
- stride 整数溢出的处理。

结合具体示例展示不同优先级进程的 stride 变化及调度顺序。

### 4.3.3 实现过程与关键代码

主要实现：

```text
proc_stride_comp_f()
stride_init()
stride_enqueue()
stride_dequeue()
stride_pick_next()
stride_proc_tick()
stride_sched_class
```

结合具体代码分析斜堆操作、进程选择、stride 更新、时间片处理及调度算法切换过程。

### 4.3.4 算法数学分析

分析并证明在持续竞争 CPU 等相应条件下，Stride 调度能够使进程长期获得的 CPU 时间份额近似与其优先级成正比。

结合理论推导与具体数值示例说明算法的比例份额调度特性。

### 4.3.5 测试与结果分析

设计并记录 Stride 调度算法的测试过程，包括：

- 基本入队、出队与进程选择；
- 不同优先级进程的调度顺序；
- stride 更新及整数溢出处理；
- `priority.c` 优先级测试；
- 理论 CPU 分配比例与实际运行结果比较。

给出实际测试程序、运行结果及分析。

### 4.3.6 相关问题与拓展思考

分析 Stride 算法的优缺点、适用场景及其与 RR 调度算法的区别，并完成指导书中的相关问题。

相关提示词见 `report/prompt.md`。

---

## 4.4 Challenge 1：其他基本调度算法

在现有 `sched_class` 调度框架基础上，进一步实现 FCFS、SJF、SRTF、HRRN 和 MLFQ 五种调度算法。

各算法均需完成独立实现与实际测试，并在统一实验条件下进行横向性能比较。

### 4.4.1 拓展算法整体设计

说明拓展调度算法的总体组织方式、公共数据结构、调度接口、算法切换机制及测试方案。

结合实际开发结果说明新增 PCB 字段、运行队列结构和其他公共接口的设计，并分析其对原有 RR、Stride 调度算法的影响。

### 4.4.2 FCFS（先来先服务）

**负责人：2413581-黄奕浩**

#### （1）算法原理与设计思路

分析到达顺序、非抢占式调度及护航效应。

#### （2）实现过程与关键代码

说明运行队列管理、进程选择及重新调度条件。

#### （3）测试与结果分析

验证进程到达顺序、实际执行顺序及长短作业混合场景下的调度性能。

---

### 4.4.3 SJF（短作业优先）

**负责人：2411302-王乐之**

#### （1）算法原理与设计思路

分析预计运行时间、短作业优先策略及非抢占式调度特点。

#### （2）实现过程与关键代码

说明预计运行时间的获取方式、运行队列组织及最短作业选择机制。

#### （3）测试与结果分析

验证长短作业混合场景下的执行顺序、平均等待时间及长作业等待问题。

---

### 4.4.4 SRTF（最短剩余时间优先）

**负责人：2411302-王乐之**

#### （1）算法原理与设计思路

分析剩余运行时间、抢占条件及其与 SJF 的区别。

#### （2）实现过程与关键代码

说明剩余时间更新、短作业到达及重新调度请求的处理机制。

#### （3）测试与结果分析

通过进程陆续到达等场景验证抢占行为，并分析响应时间、等待时间及调度开销。

---

### 4.4.5 HRRN（高响应比优先）

**负责人：2411302-王乐之**

#### （1）算法原理与设计思路

分析等待时间、预计服务时间及响应比之间的关系。

#### （2）实现过程与关键代码

说明等待时间统计、响应比计算及最高响应比进程的选择方式。

#### （3）测试与结果分析

验证等待时间增长对进程选择的影响，并分析其对长作业饥饿问题的改善效果。

---

### 4.4.6 MLFQ（多级反馈队列）

**负责人：2413581-黄奕浩**

#### （1）算法原理与设计思路

分析多级运行队列、动态优先级、时间片分配及反馈机制。

#### （2）实现过程与关键代码

说明多级队列管理、进程优先级升降、时间片管理、高优先级抢占及防止饥饿的机制。

#### （3）测试与结果分析

通过 CPU 密集型进程、交互型进程及混合负载测试，验证队列迁移、动态优先级调整及调度性能。

---

### 4.4.7 不同调度算法的综合性能比较

**负责人：三人共同完成**

#### （1）统一测试方案

设计具有可比性的测试场景，包括：

- 长短作业混合；
- 进程同时到达与陆续到达；
- 多个 CPU 密集型进程竞争；
- 不同优先级进程竞争；
- 交互型与 CPU 密集型进程混合；
- 长作业饥饿及公平性测试。

各算法根据统一测试条件完成对比实验，并结合自身特点进行专项测试。

#### （2）性能评价指标

根据实际测试能力选择以下指标进行统计：

- 平均等待时间；
- 平均周转时间；
- 平均响应时间；
- CPU 时间分配比例；
- 上下文切换次数；
- 公平性与饥饿现象。

说明各指标的含义、计算方式及数据获取方法。

#### （3）实验结果与定量分析

使用实际测试数据整理不同算法的运行结果，通过表格或图表展示各算法在不同负载下的性能差异。

对比范围包括：

```text
FCFS
SJF
SRTF
HRRN
RR
Stride
MLFQ
```

#### （4）算法优缺点及适用场景

结合算法原理与实际测试结果，分析各算法的性能特点、实现成本、调度开销及适用场景。

相关提示词见 `report/prompt.md`。

---

## 4.5 Challenge 2：CFS 调度算法（选做）

**负责人：2411302-王乐之**

### 4.5.1 算法原理

分析经典 Linux CFS 的设计思想，包括公平调度、虚拟运行时间、进程权重及最小虚拟运行时间选择机制。

### 4.5.2 设计思路与实现过程

结合 uCore 的现有调度框架，说明简化 CFS 调度器的设计方案、运行队列组织、虚拟运行时间更新及抢占机制。

给出实际实现的关键代码，并说明与经典 Linux CFS 实现之间的区别。

### 4.5.3 测试与结果分析

设计不同优先级、不同运行行为及多个进程竞争 CPU 的测试场景，验证实际实现的公平调度效果。

若未完成全部功能，应说明实际实现范围及存在的问题。

### 4.5.4 CFS 与 Stride 的比较

结合两种算法的实现与测试结果，分析其公平调度思想、权重管理、进程选择方式及实现差异。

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

课程中重要但当前基础版本尚未完整体现的知识包括多核负载均衡、CPU 亲和性、实时任务截止期调度、优先级反转与优先级继承，以及更完整的 I/O 阻塞和内核抢占机制。拓展算法完成后再根据实际实现补充相应内容。

---

# 六、测试与验证

## 6.1 编译验证

RR 基础版本执行：

```bash
cd code
make clean
make -j4
```

编译链接成功，生成 `bin/kernel`（约 1.1 MB）及 `bin/ucore.img`（约 778 KB）。既有警告包括 `kmalloc.c` 向 kva2page 传入整数地址及 `user/testbss.c` 的预期越界测试访问，未引入新的警告。最终整合版本结果待补充。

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

待 Stride 完成并整合后执行。官方测试同时引用 default_sched_class 和 stride_sched_class，目前尚无完整评分结果。

## 6.4 前序功能与拓展算法兼容性验证

当前 hello 运行、RR 专项 fork/yield/waitpid/exit 和进程状态回收检查已经通过。COW 专项回归及所有拓展算法切换后的兼容性仍待最终集成验证。

## 6.5 实验问题与解决过程

| 问题 | 定位与处理 | 验证结果 |
| :--- | :--- | :--- |
| Function1 编译后链接失败 | default_sched_class 尚未定义；完成 Function2 正式调度类，不修改评分或添加占位类 | 重编译成功 |
| QEMU 超时并重复打印 K> | 用户程序结束后进入监视器；依据真实成功标记判断运行结果 | hello 与内存检查通过 |
| 公平性汇报数值与 CPU ticks 不一致 | 核查脚本统计口径一致；按已记录 ticks 重算 Jain，原始 CSV 待复核 | 重算结果见 4.2.4 |

本阶段没有记录到需要修改 RR 正式算法的 AI 生成代码缺陷。上述为实际开发和数据核对过程中遇到的问题，未虚构错误或修复过程。最终集成问题由小组继续补充。

---

# 七、实验结果

## 7.1 功能完成情况

| 实验内容 | 负责人 | 完成情况 | 验证结果 |
| :--- | :--- | :---: | :---: |
| Function1：调度框架 | 谭锦睿 | 已完成 | 专项通过 |
| Function2：Round Robin | 谭锦睿 | 已完成 | 专项通过 |
| Function3：Stride Scheduling | 黄奕浩 | 待完成 | 待验证 |
| Challenge 1：FCFS | 黄奕浩 | 待完成 | 待验证 |
| Challenge 1：SJF | 王乐之 | 待完成 | 待验证 |
| Challenge 1：SRTF | 王乐之 | 待完成 | 待验证 |
| Challenge 1：HRRN | 王乐之 | 待完成 | 待验证 |
| Challenge 1：MLFQ | 黄奕浩 | 待完成 | 待验证 |
| Challenge 1：综合性能比较 | 三人共同完成 | 待完成 | 待验证 |
| Challenge 2：CFS（选做） | 王乐之 | 待完成 | 待验证 |

## 7.2 综合实验结果

| 验收内容 | 实验结果 |
| :--- | :--- |
| 内核与用户程序编译 | RR 基础版本通过，最终整合待验证 |
| QEMU 运行 | hello 与 RR 专项通过 |
| RR 调度测试 | 完整 9/9，快速回归 3/3 |
| Stride 调度测试 | 待验证 |
| 拓展算法切换与运行 | 待验证 |
| 前序实验功能回归测试 | 待验证 |
| 官方评分 | 待验证 |

结合最终实验结果，总结基础功能、拓展算法及整体调度系统的完成情况。

---

# 八、实验总结

当前阶段完成了 Lab6 调度框架准备及 Round Robin 调度器。通过初始化 PCB 调度字段和接入时钟节拍，建立了从时钟中断、调度请求到进程选择及切换的完整链路。RR 的五个接口维护 FIFO 顺序、队列计数和剩余时间片，能够复用已有进程管理与上下文切换机制。

独立测试在临时工程中进行，验证了接口正确性、真实时钟抢占和进程生命周期，并比较三种时间片配置。结果表明响应速度与切换频率存在明显权衡；有限 tick 精度和 QEMU 环境限制了性能测量的解释范围。后续待 Stride 和各拓展算法完成后补充统一性能比较、官方评分及最终小组总结。
