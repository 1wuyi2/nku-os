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
