# 2412771-谭锦睿 AI Prompt 记录

## Lab6 Function 1：调度框架准备与时钟节拍接入

[PROMPT]

完成本人负责的 Lab6 Function 1，在已经完成 Lab2～Lab5 代码迁移的基础上，完善进程调度所需的初始化和时钟中断处理。

主要完成：

- 在 `alloc_proc()` 中初始化 Lab6 新增的六个进程调度字段
- 在 Supervisor Timer Interrupt 处理中接入通用调度器节拍接口
- 保证进程创建、时钟中断与后续调度算法能够正确衔接
- 检查修改范围和编译结果，不提前实现具体调度算法

[RELY]

主要依据 Lab6 实验指导书、原始实验框架和当前已完成前序实验迁移的工作区：

- `code/kern/process/proc.h` 和 `proc.c`
- `code/kern/trap/trap.c`
- `code/kern/schedule/sched.h` 和 `sched.c`
- `code/libs/list.h` 和 `skew_heap.h`
- `code/kern/driver/clock.c`

整体调用关系：

```text
alloc_proc() → 初始化 PCB 及调度相关字段
do_fork() → wakeup_proc() → 进程进入就绪队列

Supervisor Timer Interrupt
    → interrupt_handler()
    → sched_class_proc_tick(current)
    → 具体调度算法的 proc_tick()
    → 必要时设置 need_resched
    → 用户态 Trap 返回前检查调度请求
```

所有字段类型、函数签名和调度接口均以当前迁移后的 Lab6 源码为准。

[GUARANTEE]

- 仅修改 `proc.c` 中的 `alloc_proc()` 和 `trap.c` 中的 `interrupt_handler()`
- 保留 Lab2～Lab5 已完成的功能，包括 COW、进程管理、内存管理及系统调用
- 不改变现有调度类接口，不在时钟中断中直接实现具体调度策略
- 不在 PCB 初始化阶段将进程提前加入运行队列
- 不修改官方测试、评分脚本及其他成员负责的调度算法
- 如编译阶段存在因 Function2 尚未完成而导致的链接错误，应如实记录，不通过临时实现规避

[SPECIFICATION]

最终完成：

1. 在 `alloc_proc()` 中初始化 `rq`、`run_link`、`time_slice`、`lab6_run_pool`、`lab6_stride` 和 `lab6_priority` 六个调度字段。
2. 将 `rq` 初始化为 `NULL`，将链表节点和斜堆节点初始化为独立状态，将时间片和 stride 初始化为 0，默认优先级设置为 1。
3. 在 `IRQ_S_TIMER` 分支中保留下一次时钟事件设置、全局 ticks 更新及原有周期性输出，并在 `current != NULL` 时调用 `sched_class_proc_tick(current)`。
4. 由通用调度接口处理 idle 进程，由具体调度算法负责时间片管理和重新调度请求。
5. 使用 `git diff`、`git diff --check` 和 `make` 检查修改与编译情况，记录 Function2 尚未完成时预期出现的 `default_sched_class` 未定义链接错误。

---

## Lab6 Function 2：Round Robin 调度算法

[PROMPT]

完成本人负责的 Lab6 Function 2，实现 Round Robin 时间片轮转调度算法。

主要完成：

- 实现 RR 调度器的初始化、入队、出队、进程选择和时钟节拍五个接口
- 使用 FIFO 双向链表维护就绪进程
- 实现时间片分配、递减、耗尽后的重新调度请求
- 注册默认调度类，完成内核编译、链接及 QEMU 启动验证

[RELY]

主要依据 Lab6 实验指导书及完成 Function1 后的当前工作区：

- `code/kern/schedule/default_sched.c`
- `code/kern/schedule/default_sched.h`
- `code/kern/schedule/sched.h` 和 `sched.c`
- `code/kern/process/proc.h` 和 `proc.c`
- `code/kern/trap/trap.c`
- `code/libs/list.h`

整体调用关系：

```text
wakeup_proc() → RR_enqueue()

时钟中断 → sched_class_proc_tick()
    → RR_proc_tick()
    → 时间片耗尽 → need_resched = 1

schedule()
    → 当前进程仍可运行时重新入队
    → RR_pick_next()
    → RR_dequeue()
    → proc_run()（需要切换时）
```

[GUARANTEE]

- 本阶段仅修改 `code/kern/schedule/default_sched.c`
- 通过 `default_sched_class` 注册 RR 调度器，保持与现有通用调度框架兼容
- 入队和出队操作同步维护链表节点、运行队列归属及进程数量
- `RR_pick_next()` 只负责选择进程，不执行出队
- 时间片耗尽时仅设置 `need_resched`，不直接调用 `schedule()`
- 不修改公共数据结构、官方测试、评分脚本及其他调度算法
- 编译和运行结果必须来自实际测试

[SPECIFICATION]

最终完成：

1. 实现 `RR_init()`，初始化运行队列链表、进程计数及最大时间片。
2. 实现 `RR_enqueue()`，将进程插入队尾；时间片为 0 或超过上限时重新分配完整时间片，否则保留剩余时间片，并更新队列归属和进程计数。
3. 实现 `RR_dequeue()`，检查进程节点及队列状态，通过 `list_del_init()` 移除并重新初始化链表节点，同时减少进程计数。
4. 实现 `RR_pick_next()`，在非空队列中返回队首进程，空队列返回 `NULL`，保持选择与出队操作分离。
5. 实现 `RR_proc_tick()`，安全递减当前进程的剩余时间片，耗尽时设置 `need_resched`，防止时间片继续减为负数。
6. 定义 `default_sched_class`，将上述五个接口注册为 `RR_scheduler`。
7. 执行 `make clean`、`make -j4` 和 `make qemu`，验证内核正常链接、调度器初始化、用户程序执行与退出，以及内核内存检查。

---

## Lab6 Function 1、Function 2：专项测试与 RR 时间片性能分析

[PROMPT]

在已经完成 Function1 和 Function2 的基础上，设计独立的专项测试，验证调度字段初始化、RR 调度接口、真实时钟抢占、多进程轮转及进程生命周期，同时分析不同时间片长度对 RR 调度性能的影响。

主要完成：

- 检查 Function1 新增调度字段的初始化及调度节拍传递
- 验证 RR 调度器五个接口的正确性和边界行为
- 构造多个 CPU 密集型用户进程，验证真实时钟抢占和 FIFO 轮转
- 比较不同时间片长度下的响应时间、等待时间、周转时间、上下文切换次数及公平性
- 编写可重复运行的自动化测试脚本，根据真实数据补充实验报告

[RELY]

主要依据已经实现的 Function1 和 Function2，以及当前工作区中的以下文件：

- `code/kern/process/proc.c` 和 `proc.h`
- `code/kern/trap/trap.c`
- `code/kern/schedule/default_sched.c`
- `code/kern/schedule/sched.c` 和 `sched.h`
- `code/kern/driver/clock.c`
- `code/user/` 下的用户程序及系统调用接口
- `code/tools/` 下已有的测试和注入机制
- `code/Makefile`

测试应基于真实的 `default_sched_class`、`alloc_proc()`、`schedule()` 和 `proc_run()`，而不是独立重新编写一套 RR 模拟算法。

[GUARANTEE]

- 仅新增 `code/tools/test_rr.c` 和 `code/tools/test_rr.py`
- 不修改正式的 RR 调度器、进程管理模块和时钟中断实现
- 不修改官方评分标准、官方测试及正式构建系统
- 所有测试注入、统计探针、时间片参数调整和专用用户程序均放在临时源码副本中
- 每组实验独立编译、运行和统计，完成后自动清理临时目录
- 区分接口正确性测试、QEMU 实际运行测试和性能分析
- 对无法在共享测试内核中安全执行的断言测试标记为 SKIP，并说明原因
- 不伪造、推测或人为调整测试数据

[SPECIFICATION]

最终完成：

1. 在 `test_rr.c` 中检查 `alloc_proc()` 对六个调度字段的实际初始化结果，并验证时钟中断向通用调度接口传递节拍的行为。
2. 通过真实 RR 调度类接口检查运行队列初始化、FIFO 入队与选择、不同位置节点的删除、进程计数、时间片重置、时钟节拍处理和空队列边界。
3. 构造三个 CPU 密集型子进程，使其核心计算循环不主动调用 `yield()`，记录真实时钟节拍、抢占请求和进程切换顺序，验证 RR 的循环调度行为。
4. 覆盖 `fork`、`yield`、`waitpid` 和 `exit` 等进程生命周期操作，检查退出状态及进程回收是否正常。
5. 在 `test_rr.py` 中实现临时源码复制、测试注入、自动编译、QEMU 启动、结果解析及临时目录清理。
6. 分别设置 `MAX_TIME_SLICE` 为 1、5、10，每组进行三次独立实验，共九次运行，并提供快速测试模式。

   ```bash
   python3 tools/test_rr.py
   python3 tools/test_rr.py --quick
   ```

7. 统一统计首次响应时间、累计等待时间、周转时间、CPU ticks、真实上下文切换次数和全部测试进程完成时间，以 Jain 公平指数评价同等工作负载下的 CPU 时间分配情况。
8. 根据实际测试结果分析时间片长度对响应速度、切换频率及公平性的影响，并说明 QEMU 宿主机负载、tick 统计粒度和测试探针开销带来的局限。

---

# 2413581-黄奕浩 AI Prompt 记录

## Lab6 Function 3

[PROMPT]

完成本人负责的 Lab6 Function 3，实现 Stride Scheduling。

主要完成：

- 实现 stride 比较函数及调度器的初始化、入队、出队、选择和时钟节拍接口
- 使用斜堆组织可运行进程，选出累计 stride 最小的进程，再按优先级更新它的 stride
- 处理空队列、优先级为零、无符号回绕以及休眠进程重新入队
- 运行专项测试、`priority.c` 和官方评分，根据真实结果补充 `report.md`

[RELY]

主要依据当前 Lab6 指导书和工作区：

- `code/kern/schedule/default_sched_stride.c`
- `code/kern/schedule/sched.h`、`sched.c` 和 `default_sched.h`
- `code/kern/process/proc.h`、`proc.c` 和 `code/kern/trap/trap.c`
- `code/libs/skew_heap.h` 中的初始化、插入、删除及节点比较接口
- `code/user/priority.c` 和 `code/tools` 中的实验测试入口

整体调用关系：

```text
时钟中断 → sched_class_proc_tick() → stride_proc_tick()
检查 need_resched → schedule()
    → enqueue()（当前进程仍可运行时）
    → pick_next() → dequeue() → proc_run()（需要切换时）
```

所有函数签名、运行队列字段和调用顺序均以当前 Lab6 代码为准。

[GUARANTEE]

- 通过 `stride_sched_class` 接入现有框架，以 `SCHED=stride` 选择策略
- 保留原实验注释，用学号 `2413581` 标识本人代码
- 入队和出队同步维护斜堆节点、队列归属及进程数量，空队列返回 `NULL`
- 专项测试放在 `code/tools`，使用临时副本构建并清理，结果在终端显示
- 报告区分固定节拍下的调度次数、`priority.c` 实际循环计数和官方评分

[SPECIFICATION]

最终完成：

1. `proc_stride_comp_f()` 和 `stride_init()`，使用 32 位无符号差值比较堆节点，初始化队列和虚拟时钟。
2. `stride_enqueue()` 和 `stride_dequeue()`，维护节点和队列状态。结合虚拟时钟及进程保存的基准修正落后的 stride。
3. `stride_pick_next()`，取堆根并更新累计值。步长使用 `BIG_STRIDE / priority`，零优先级按 1 处理，步长最小为 1。被选择的堆根由框架紧接着出队。
4. `stride_proc_tick()`，扣减剩余时间片，耗尽时设置 `need_resched`。
5. 用 `python3 tools/test_schedulers.py stride` 验证空堆、节点删除、回绕、时间片和优先级比例，运行 `priority.c` 并用 `make grade SCHED=stride GDB=gdb-multiarch` 检查官方用例。
6. 在报告中说明半圈比较的取值边界、累计 stride 差值有界的条件，以及时段分配近似与优先级成正比的原因。

---

## Lab6 Challenge 1：FCFS

[PROMPT]

完成本人负责的 FCFS 调度算法。

主要完成：

- 用 FIFO 链表记录进程进入就绪队列的顺序
- 实现非抢占式调度，验证长作业先到时对短作业等待时间的影响
- 使用统一的调度接口和测试入口，根据结果补充 `report.md`

[RELY]

主要依据当前 Lab6 工作区：

- `code/kern/schedule/sched.h`、`sched.c` 和 `default_sched.h`
- `code/kern/process/proc.h` 中的 `run_link` 和 `rq`
- `code/libs/list.h` 的链表初始化、插入、删除及取首节点操作
- `code/Makefile` 与 `code/tools/test_schedulers.py`

整体调用关系：

```text
进程变为可运行 → 队尾入队
退出、阻塞或主动让出 → schedule() → 选择并取出队首进程
```

[GUARANTEE]

- 通过 `fcfs_sched_class` 提供统一的五项操作，以 `SCHED=fcfs` 选择策略
- 队列链接、进程归属和计数一致，空队列交给框架走 idle 路径
- 算法测试放在 `code/tools`，使用与其他策略相同的混合负载比较指标

[SPECIFICATION]

最终完成：

1. 在 `default_sched_fcfs.c` 初始化空队列，从队尾加入进程，由选择接口返回队首，再由出队接口移除节点并清理归属。
2. 时钟节拍不请求抢占。框架因退出、阻塞或主动让出调用调度时，继续按队列顺序派发。
3. 用 `python3 tools/test_schedulers.py fcfs` 检查到达顺序、空队列、跨多个节拍的非抢占行为及真实用户进程的退出和回收。
4. 在报告中对比混合负载的响应、等待、周转和切换次数，并说明护航效应。

---

## Lab6 Challenge 1：MLFQ

[PROMPT]

完成本人负责的 MLFQ 调度算法。

主要完成：

- 实现三级优先级队列，以不同时间片区分进程的 CPU 使用行为
- 实现降级、同级轮转、高优先级抢占和周期提升
- 覆盖休眠、唤醒和主动让出后的时间片处理，根据结果补充 `report.md`

[RELY]

主要依据当前 Lab6 工作区：

- `code/kern/schedule/sched.h`、`sched.c` 和 `default_sched.h`
- `code/kern/process/proc.h`、`proc.c` 中的调度字段和初始化位置
- `code/kern/trap/trap.c` 中的时钟节拍转发及重新调度检查
- `code/libs/list.h`、`code/Makefile` 和 `code/tools/test_schedulers.py`

整体调用关系：

```text
新进程进入最高级 → 最高就绪级别优先 → 同级按 FIFO 派发
时钟节拍 → 扣减配额 → 耗尽降级或发现更高级等待者时请求调度
达到提升周期 → 重置级别与配额 → 重新调度
```

[GUARANTEE]

- 通过 `mlfq_sched_class` 提供统一的五项操作，以 `SCHED=mlfq` 选择策略
- 使用同一条按优先级排序的队列，同级进程维持入队顺序
- 测试放在 `code/tools`，验证队列行为与实际用户负载，在报告中分别记录两类结果

[SPECIFICATION]

最终完成：

1. 在 `default_sched_mlfq.c` 实现三级调度，时间片分别为 `MAX_TIME_SLICE` 的 1、2、4 倍。新进程从最高级开始。
2. 同级采用 FIFO 轮转。耗尽时间片时降一级，最低级继续轮转。阻塞或主动让出时保留剩余配额。
3. 若当前进程级别较低且有更高级进程等待，在下一时钟节拍设置 `need_resched`。
4. 每经过 `20 * MAX_TIME_SLICE` 个非空闲节拍提升运行及就绪进程。睡眠进程再次入队时依据提升代数同步级别及配额。
5. 用 `python3 tools/test_schedulers.py mlfq` 检查同级顺序、耗尽降级、抢占、周期提升与唤醒，并运行真实用户负载。在报告中说明混合负载数据的统计口径。

---

# 2411302-王乐之 AI Prompt 记录

## Lab6 Challenge 1 与 Challenge 2

[PROMPT]

本次给 Codex 的原始请求如下，附件为 `nku-os-lab6 (1).zip`。

> 完成我王乐之对应的lab6相关任务，并上传到[https://github.com/1wuyi2/nku-os.git](https://github.com/1wuyi2/nku-os.git)的lab6分支里面

以下记录按实际实现整理。

[RELY]

依据 `report/report.md` 的分工和测试模板，阅读 `sched_class`、`wakeup_proc()`、`schedule()`、进程创建与时钟中断路径，以及已有的 `tools/test_schedulers.c` 和 `tools/test_schedulers.py`。CFS 原理参考 [Linux 内核文档](https://docs.kernel.org/scheduler/sched-design-CFS.html)。

[GUARANTEE]

保留默认 RR、原有 `fork()` 和官方评分文件。实验提示量独立于优先级。按固定节拍模型与用户态运行分别报告数据，保留实测日志。

[SPECIFICATION]

1. 在 `default_sched_jobs.c` 中实现 SJF、SRTF、HRRN 和简化 CFS，经 `SCHED` 参数选择。
2. 增加可选的 `fork_estimated(ticks)`。SRTF 在唤醒与时钟节拍检查剩余时间，HRRN 用交叉乘法比较响应比，CFS 按权重累计虚拟时间。
3. 在 QEMU 中验证同长 FIFO、抢占与恢复、估计耗尽、等待补偿、权重份额和唤醒。对八种策略分别进行同时到达与陆续到达的定量比较。
4. 记录 QEMU 版本兼容问题、RR 回归、官方评分与用户程序结果。复现命令及原始输出见报告 6.4 节。
