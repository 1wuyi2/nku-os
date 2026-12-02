# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
| --- | --- |
| 实验名称 | Lab5：用户程序 |
| 小组成员 | 2412771-谭锦睿、2413581-黄奕浩、2411302-王乐之 |
| 完成日期 | 2026-12-01 |
| 实验分支 | `lab5` |
| 代码目录 | `code/` |
| 报告目录 | `report/` |

---

## 小组分工

### 练习分工

| 成员 | 负责内容 |
| --- | --- |
| 2412771-谭锦睿 | 功能模块一：用户态系统调用；功能模块二：创建并加载第一个用户进程。 |
| 2413581-黄奕浩 | 功能模块三：复制用户进程。 |
| 2411302-王乐之 | 功能模块四：进程退出、让出与终止相关功能。 |
| 三人共同完成 | 最终代码整合、编译运行、官方测试以及实验报告整理。 |

### 拓展任务分工

| 成员 | 负责内容 |
| --- | --- |
| 2412771-谭锦睿 | 用户程序预加载与普通操作系统程序加载方式分析。 |
| 2413581-黄奕浩 | Copy on Write / Dirty COW。 |
| 2411302-王乐之 | 使用 GDB 跟踪用户态系统调用进入与返回过程。 |

### 任务完成情况

- [x] 建立 Lab5 分支并导入实验代码
- [x] 补全 Lab2 / Lab3 / Lab4 前序依赖
- [x] 修改 `RESTORE_ALL`，支持用户态 / 内核态双向异常返回
- [x] 功能模块一：用户态系统调用
- [x] 功能模块二：创建并加载第一个用户进程
- [x] 功能模块三：复制用户进程
- [x] 功能模块四：进程退出、让出与终止
- [x] 用户程序预加载方式分析
- [x] Copy on Write 实现与 Dirty COW 原理分析、写入隔离验证
- [x] GDB 系统调用调试（真实日志与三张终端截图）
- [x] 完成实验代码整合
- [x] 完成编译验证
- [x] 完成 QEMU 运行验证
- [x] 完成官方测试（实际 130/130，见 6.3）
- [x] 完成实验报告（真实截图已补充）
- [x] 整理实际使用的 Prompt

### 报告分工

| 成员 | 报告负责内容 |
| --- | --- |
| 2412771-谭锦睿 | 用户态系统调用、第一个用户进程创建与加载、用户程序预加载方式分析 |
| 2413581-黄奕浩 | 用户进程复制、Copy on Write / Dirty COW |
| 2411302-王乐之 | 进程退出、让出与终止、GDB 系统调用调试 |
| 三人共同完成 | 实验整体逻辑、测试记录、实验结果和最终报告整理 |

实际使用的 Prompt 统一整理在：

```text
report/prompt.md
```

---

# 一、实验目的

Lab5 在前面物理内存管理、虚拟内存、Trap 机制以及内核线程管理的基础上进一步加入用户进程，使用户程序能够运行在用户态，并通过系统调用请求内核提供服务。

主要目标如下：

1. 理解用户态与内核态之间的区别及切换过程；
2. 理解用户程序通过 `ecall` 发起系统调用的过程；
3. 理解系统调用号、参数和返回值的传递方式；
4. 理解系统调用的异常入口和分发机制；
5. 理解第一个用户进程的创建过程；
6. 理解 ELF 用户程序加载到用户地址空间的过程；
7. 理解 `mm_struct`、`vma_struct` 与页表之间的关系；
8. 理解用户程序第一次从内核态进入用户态的过程；
9. 理解 `fork()` 创建用户子进程的基本过程；
10. 理解进程退出、等待、让出 CPU 和终止机制；
11. 完成 Lab5 要求的四个功能模块，并进行编译、运行和测试验证。

---

# 二、实验环境

## 2.1 系统与开发环境

| 项目 | 环境 |
| --- | --- |
| 主机环境 | Windows + WSL2 Ubuntu 24.04 |
| 目标架构 | RISC-V 64 |
| 交叉编译工具链 | `riscv64-unknown-elf-*` |
| 虚拟机 | QEMU |
| 固件 | OpenSBI |
| 调试工具 | RISC-V GDB |
| 版本管理 | Git |
| 实验分支 | `lab5` |

## 2.2 AI 工具

| 成员 | AI 工具 | 用途 |
| --- | --- | --- |
| 2412771-谭锦睿 | ChatGPT / Codex | 系统调用、用户进程创建与程序加载的理解、实现和检查辅助 |
| 2413581-黄奕浩 | ChatGPT / Codex | 用户进程复制及拓展任务实现辅助 |
| 2411302-王乐之 | ChatGPT / Codex | 进程控制及 GDB 调试辅助 |

完整 Prompt 见：

```text
report/prompt.md
```

---

# 三、实验整体逻辑分析

## 3.1 Lab5 主要内容

Lab5 主要包含四个功能模块：

```text
功能模块一：用户态系统调用
    ↓
exception_handler()
syscall()
sys_exit()
sys_fork()
sys_wait()
sys_exec()
sys_yield()
sys_kill()
sys_getpid()
sys_putc()
sys_pgdir()

功能模块二：创建并加载第一个用户进程
    ↓
alloc_proc()
init_main()
user_main()
kernel_thread()
kernel_execve()
do_execve()
load_icode()
do_wait()

功能模块三：复制用户进程
    ↓
do_fork()
copy_mm()
dup_mmap()
copy_range()

功能模块四：进程控制
    ↓
do_exit()
do_yield()
do_kill()
```

四个功能之间的关系可以概括为：

```text
创建并加载用户程序
        ↓
进入用户态
        ↓
用户程序发起系统调用
        ↓
进入内核
        ↓
fork 创建新的用户进程
        ↓
继续执行和调度
        ↓
exit / wait / yield / kill
```

---

## 3.2 与前序实验的联系

Lab5 继续使用前面实验已经实现的功能：

```text
Lab2
→ 物理内存管理、Page、PTE、页表

Lab3
→ Trap、TrapFrame、SAVE_ALL、RESTORE_ALL、sret

Lab4
→ proc_struct、内核线程、调度、上下文切换
```

Lab5 starter 中需要补回前序实验已经完成的相关代码。

其中需要特别修改的是 Lab3 中的：

```text
RESTORE_ALL
```

Lab3 中该宏只需要支持纯内核态环境，而 Lab5 开始运行用户程序，因此需要扩展为同时支持：

```text
用户态 Trap
    ↓
返回用户态

内核态 Trap
    ↓
返回内核态
```

需要结合：

```text
sstatus
SSTATUS_SPP
sscratch
sp
```

判断返回的特权级并正确恢复用户栈或内核栈。

其余前序实验代码主要作为 Lab5 的已有基础使用。

---

## 3.3 Lab5 总体执行流程

整体执行过程可以概括为：

```text
kern_init()
    ↓
proc_init()
    ↓
创建 idleproc
    ↓
创建 initproc
    ↓
init_main()
    ↓
创建 user_main
    ↓
user_main()
    ↓
kernel_execve()
    ↓
do_execve()
    ↓
load_icode()
    ↓
建立用户地址空间
    ↓
加载用户程序
    ↓
构造 TrapFrame
    ↓
sret
    ↓
进入用户态
    ↓
用户程序执行
    ↓
ecall
    ↓
Trap
    ↓
exception_handler()
    ↓
syscall()
    ↓
具体系统调用
    ↓
返回用户态
```

---

# 四、实验内容与实现

## 4.1 功能模块一：用户态系统调用

**负责人：2412771-谭锦睿**

### 4.1.1 任务要求

本功能负责建立用户态程序进入内核的系统调用通路。

按照实验指导书，需要更新和完善：

```text
exception_handler()

syscall()

sys_exit()
sys_fork()
sys_wait()
sys_exec()
sys_yield()
sys_kill()
sys_getpid()
sys_putc()
sys_pgdir()
```

主要文件：

```text
kern/trap/trap.c
kern/syscall/syscall.c
```

同时需要参考：

```text
libs/unistd.h
user/libs/syscall.c
```

用户态系统调用整体过程为：

```text
用户程序
    ↓
用户态系统调用封装
    ↓
准备系统调用号和参数
    ↓
ecall
    ↓
CAUSE_USER_ECALL
    ↓
exception_handler()
    ↓
syscall()
    ↓
sys_xxx()
    ↓
do_xxx()
    ↓
返回结果
    ↓
异常返回
    ↓
用户程序继续执行
```

其中主要使用：

```text
a0
→ 系统调用号

a1 ~ a5
→ 系统调用参数
```

在处理用户态 `ecall` 时，还需要正确修改 `epc`，使异常返回以后从 `ecall` 的下一条指令继续执行。

---

### 4.1.2 主要涉及知识

- U Mode；
- S Mode；
- `ecall`；
- `CAUSE_USER_ECALL`；
- Trap；
- `TrapFrame`；
- `epc` / `sepc`；
- 系统调用号；
- 寄存器传参；
- 系统调用分发；
- `current`；
- `current->tf`；
- 用户地址检查；
- `sret`。

---

### 4.1.3 实现过程

实现前先核对了当前工程的 `trapframe` 布局、用户库系统调用封装和 `do_xxx()` 声明。`user/libs/syscall.c` 使用 `a0` 传递系统调用号，使用 `a1` 至 `a5` 传递最多五个参数，并从 `a0` 取回返回值。

`exception_handler()` 遇到 `CAUSE_USER_ECALL` 时，先将 `epc` 增加 4，再调用 `syscall()`。RISC-V 的 `ecall` 为 4 字节指令，因此返回用户态后会从其下一条指令继续执行。非法指令和断点原有的变长指令推进逻辑保持不变。

`syscall()` 从 `current->tf` 取得 TrapFrame，读取 `a0`，并将 `a1` 至 `a5` 保存为参数数组。只有系统调用号在分发表范围内且对应函数指针非空时才调用 `sys_xxx()`；否则按当前 Lab5 测试约定返回 `-E_INVAL`。最终结果写回 `tf->gpr.a0`。

各包装函数的实际参数传递为：

- `sys_exit(error_code)` 调用 `do_exit(error_code)`；
- `sys_fork()` 调用 `do_fork(0, current->tf->gpr.sp, current->tf)`；
- `sys_wait(pid, code_store)` 检查非空的可写 `code_store` 后调用 `do_wait()`；
- `sys_exec(name, len, binary, size)` 检查名称和程序数据的可读区间后调用 `do_execve()`；
- `sys_yield()` 和 `sys_kill(pid)` 分别调用 `do_yield()` 和 `do_kill()`；
- `sys_getpid()` 返回 `current->pid`；
- `sys_putc(c)` 调用 `cputchar(c)`；
- `sys_pgdir()` 调用工程已声明的 `print_pgdir()`。

当前 `user/libs/syscall.c` 尚没有 `SYS_exec` 的用户封装；Function 1 按当前 `do_execve(const char *, size_t, unsigned char *, size_t)` 的真实声明完成了 `a1` 至 `a4` 的内核分发布局，未越界实现 Function 2 的 `kernel_execve()` 或 `do_execve()`。

整体调用链为：

```text
用户程序
    ↓
user/libs/syscall.c
    ↓
准备寄存器
    ↓
ecall
    ↓
exception_handler()
    ↓
识别 CAUSE_USER_ECALL
    ↓
syscall()
    ↓
读取系统调用号和参数
    ↓
调用对应 sys_xxx()
    ↓
执行具体内核功能
    ↓
写回返回值
```

---

### 4.1.4 关键代码

用户态 `ecall` 分支的关键点是单独处理并立即返回，避免再进入非法指令和断点使用的指令长度判定：

```c
case CAUSE_USER_ECALL:
    tf->epc += 4;
    syscall();
    return;
```

分发器依次检查范围和函数指针，并把返回值写回 `a0`：

```c
if (num < NUM_SYSCALLS && syscalls[num] != NULL) {
    tf->gpr.a0 = syscalls[num](arg);
}
else {
    tf->gpr.a0 = -E_INVAL;
}
```

---

### 4.1.5 Prompt

完整 Prompt 见：

```text
report/prompt.md
```

---

### 4.1.6 测试与验证

实际执行了：

```bash
cd ~/os-lab/nku-os/code
make clean
make -j4
```

`kern/trap/trap.c` 和 `kern/syscall/syscall.c` 均成功编译，所有用户库与用户测试程序也已编译。最终内核链接失败，未定义符号为 `do_execve`、`do_wait`、`do_exit`、`do_yield`、`do_kill` 和 `print_pgdir`。前五个分别属于尚未完成的 Function 2 和 Function 4；`print_pgdir()` 已在 `pmm.h` 中声明，但当前 starter 没有函数定义。本轮未为通过链接而越界增加临时实现。

`git diff --check` 实际执行时无输出，未发现空白错误。由于完整内核未能链接，本轮未运行 QEMU 和 grade，也未将它们记录为通过。

---

## 4.2 功能模块二：创建并加载第一个用户进程

**负责人：2412771-谭锦睿**

### 4.2.1 任务要求

本功能负责建立并加载第一个用户进程，使系统从只能执行内核线程进一步发展为能够运行用户程序。

主要需要更新和完善：

```text
alloc_proc()

init_main()

kernel_thread()

do_wait()

user_main()

kernel_execve()

do_execve()

load_icode()
```

主要文件：

```text
kern/process/proc.c
```

整体过程为：

```text
proc_init()
    ↓
建立 initproc
    ↓
init_main()
    ↓
建立用户程序执行实体
    ↓
user_main()
    ↓
kernel_execve()
    ↓
do_execve()
    ↓
load_icode()
    ↓
建立用户地址空间
    ↓
加载用户程序
    ↓
建立用户栈
    ↓
构造 TrapFrame
    ↓
进入用户态
```

---

### 4.2.2 `proc_struct` 的扩展

Lab5 中需要进一步利用 `proc_struct` 中和进程关系有关的字段。

重点包括：

```text
parent
→ 父进程

cptr
→ 子进程

yptr
→ younger sibling

optr
→ older sibling

wait_state
→ 等待状态
```

同时继续使用：

```text
state
pid
kstack
need_resched
mm
context
tf
pgdir
```

等已有成员。

---

### 4.2.3 `init_main()`

`init_main()` 是用户进程启动过程中的重要内核线程入口。

总体关系：

```text
proc_init()
    ↓
kernel_thread()
    ↓
init_main()
```

实现中，`proc_init()` 通过 `kernel_thread(init_main, NULL, 0)` 创建 PID 1，再通过 `find_proc()` 设置 `initproc` 并命名为 `init`。`init_main()` 继续创建执行 `user_main()` 的内核线程，并用 `do_wait(0, NULL)` 回收子进程。

当前 `do_fork()` 中的 Lab5 父子链更新属于 Function 3，因此完整等待链仍依赖 Function 3 将新进程接入 `cptr/yptr/optr`。

---

### 4.2.4 `user_main()`

`user_main()` 用于从已有内核线程执行流过渡到用户程序加载过程。

主要关系：

```text
init_main()
    ↓
创建 user_main
    ↓
user_main()
    ↓
kernel_execve()
```

`user_main()` 使用 starter 提供的用户程序嵌入符号。普通构建时执行 `KERNEL_EXECVE(hello)`；grade 通过 `TEST`、`TESTSTART` 和 `TESTSIZE` 指定程序时，执行 `KERNEL_EXECVE2(TEST, TESTSTART, TESTSIZE)`。本轮没有创建额外用户程序。

---

### 4.2.5 `kernel_execve()`

`kernel_execve()` 用于从当前内核执行环境启动用户程序。

它需要连接：

```text
内核线程执行流
    ↓
exec
    ↓
用户程序执行流
```

实现中先调用 `do_execve()`。装载成功后不作普通 C 函数返回，而是调用 `forkrets(current->tf)` 进入现有 `__trapret`。`RESTORE_ALL` 恢复新的用户 TrapFrame，再由 `sret` 首次进入 U Mode。

---

### 4.2.6 `do_execve()`

`do_execve()` 用于用一个新的用户程序替换当前进程原来的执行内容。

可以概括为：

```text
当前进程
    ↓
处理原地址空间
    ↓
加载新的程序
    ↓
建立新的执行现场
```

进程本身仍然存在，但运行的程序被替换。`do_execve()` 先校验并复制进程名。对已有用户地址空间的调用者，先将 ELF 复制到内核缓冲区，避免释放旧页表后访问失效用户指针。

随后切换至 `boot_pgdir`，通过 `mm_count_dec()`、`exit_mmap()`、`put_pgdir()` 和 `mm_destroy()` 释放不再共享的旧地址空间，再调用 `load_icode()`。若旧空间已释放后装载失败，则调用 Function 4 的 `do_exit()`。

---

### 4.2.7 `load_icode()`

`load_icode()` 是用户程序装载过程中的核心函数。

主要流程包括：

```text
创建 mm_struct
    ↓
建立用户页表
    ↓
解析 ELF
    ↓
遍历 Program Header
    ↓
建立 VMA
    ↓
分配物理页
    ↓
建立虚拟地址映射
    ↓
加载代码段和数据段
    ↓
建立用户栈
    ↓
设置 TrapFrame
```

主要涉及：

```text
elfhdr
proghdr

mm_struct
vma_struct

mm_map()
page_insert()
pgdir_alloc_page()

USTACKTOP
USTACKSIZE

PTE_U
PTE_R
PTE_W
PTE_X
```

实现先检查 ELF 头、Program Header 大小与边界、入口地址，然后遍历 `ELF_PT_LOAD` 段。`ELF_PF_R/W/X` 分别转换为 `VM_READ/WRITE/EXEC` 和 `PTE_R/W/X`，所有用户映射增加 `PTE_U`。

装载从 `ROUNDDOWN(p_va, PGSIZE)` 起逐页分配，每页先清零，再只复制与 `[p_va, p_va+p_filesz)` 相交的部分，因此可处理非页对齐地址、跨页数据和 `p_memsz > p_filesz` 的 BSS。

用户栈 VMA 使用 `[USTACKTOP-USTACKSIZE, USTACKTOP)`，并在栈顶初始分配 4 个可读写用户页。完成后设置 `current->mm/current->pgdir`，更新 `satp` 并刷新 TLB。

---

### 4.2.8 第一次进入用户态

完成用户程序加载后，需要为用户程序准备正确的 TrapFrame。

最终：

```text
TrapFrame
    ↓
RESTORE_ALL
    ↓
sret
    ↓
U Mode
    ↓
用户程序入口
```

需要正确设置：

```text
epc
sp
sstatus
```

等状态。

实际 TrapFrame 整体清零，`epc` 设为 ELF `e_entry`，`sp` 设为 `USTACKTOP`，`sstatus` 清除 `SSTATUS_SPP` 和 `SSTATUS_SIE`、置位 `SSTATUS_SPIE`。这与当前 `RESTORE_ALL` 通过 `SPP` 判断用户返回并设置 `sscratch` 的逻辑一致。

---

### 4.2.9 `do_wait()`

`do_wait()` 用于父进程等待子进程结束。

基本过程：

```text
查找目标子进程
    ↓
检查是否已经退出
    ↓
已退出
→ 进行回收

尚未退出
→ 当前进程等待
→ schedule()
```

`do_wait()` 先检查非空 `code_store` 是否为可写用户区间。`pid != 0` 时只接受属于当前进程的指定子进程；`pid == 0` 时沿 `cptr/optr` 查找任意子进程。

对 `PROC_ZOMBIE` 子进程，先取退出码，在关中断区间用 `unhash_proc()` 和 `remove_links()` 移除进程，再用 `put_kstack()` 和 `kfree()` 回收资源。如果子进程仍在运行，父进程进入 `PROC_SLEEPING/WT_CHILD` 并调用 `schedule()`，醒来后重新检查。

---

### 4.2.10 主要涉及知识

- 用户进程；
- `proc_struct`；
- 父子进程关系；
- `mm_struct`；
- `vma_struct`；
- ELF；
- Program Header；
- 用户虚拟地址空间；
- 用户栈；
- TrapFrame；
- `sstatus`；
- `sret`；
- `exec`；
- `wait`。

---

### 4.2.11 实现过程

先扫描所有 Function 2 标记，保留 Lab4 已有的内核线程、`copy_thread()` 和 `proc_run()` 基础。`alloc_proc()` 显式初始化 Lab5 父子关系与等待字段。`kernel_thread()` 继续设置 `SPP=1`，保证普通内核线程返回 S Mode。

随后完成 `init_main/user_main/kernel_execve/do_execve/load_icode/do_wait`，并在 `proc_init()` 中创建 `initproc`。没有修改 Function 3 的 `do_fork/copy_mm/dup_mmap/copy_range`，也没有实现 Function 4 主体。

---

### 4.2.12 关键代码

进入统一 Trap 返回路径：

```c
int ret = do_execve(name, strlen(name), binary, size);
if (ret == 0) {
    forkrets(current->tf);
}
```

用户态 TrapFrame 的关键状态：

```c
tf->gpr.sp = USTACKTOP;
tf->epc = (uintptr_t)elf->e_entry;
tf->status = (read_csr(sstatus) | SSTATUS_SPIE) &
             ~(SSTATUS_SPP | SSTATUS_SIE);
```

---

### 4.2.13 Prompt

完整 Prompt 见：

```text
report/prompt.md
```

---

### 4.2.14 测试与验证

实际先执行 `make obj/kern/process/proc.o`，`proc.c` 单文件编译通过。随后执行：

```bash
cd ~/os-lab/nku-os/code
make clean
make -j4
```

Function 2、Function 1、用户库和全部用户程序均成功编译。最终链接阶段已不再报告 `do_execve()` 或 `do_wait()` 缺失，但仍因 Function 4 未完成的 `do_exit()`、`do_yield()`、`do_kill()` 和 starter 仅声明未定义的 `print_pgdir()` 而失败。

因内核未能链接，本轮没有运行 QEMU 或 grade，也没有修改 Function 3/4 或增加临时桩强行通过。

---

## 4.3 功能模块三：复制用户进程

**负责人：2413581-黄奕浩**

### 4.3.1 任务要求

本功能主要完成用户进程复制。

主要函数包括：

```text
do_fork()
copy_mm()
dup_mmap()
copy_range()
```

主要文件：

```text
kern/process/proc.c
kern/mm/vmm.c
kern/mm/pmm.c
```

整体关系：

```text
fork()
    ↓
do_fork()
    ↓
copy_mm()
    ↓
dup_mmap()
    ↓
copy_range()
    ↓
建立新的用户子进程
```

---

### 4.3.2 主要涉及知识

- `fork()`；
- `proc_struct`；
- `mm_struct`；
- `vma_struct`；
- 用户地址空间复制；
- 页表；
- TrapFrame；
- 父子进程关系。

---

### 4.3.3 实现过程

`do_fork()` 先检查进程数量和参数，再依次申请 PCB、分配内核栈、调用 `copy_mm()` 准备地址空间，并由 `copy_thread()` 在子进程内核栈顶复制 TrapFrame。准备成功后，函数在关闭中断的临界区内分配 PID、加入哈希表，并调用 `set_links()` 同时维护全局进程链表和父子、兄弟关系，最后将子进程唤醒。父进程得到子 PID，子进程 TrapFrame 中的 a0 被置为 0，符合 fork 的两种返回语义。

`copy_mm()` 将三种情况分开处理：内核线程没有用户 mm，直接保持为空；`CLONE_VM` 共享父进程 mm 并增加引用计数；普通用户进程创建新的 mm 和根页表，在锁定父 mm 后调用 `dup_mmap()`。复制失败时依次撤销已建立的映射、页表和 mm，避免产生半初始化的子进程。

`dup_mmap()` 按父进程 VMA 链表的顺序复制起止地址和访问权限，再对每个区间调用 `copy_range()`。默认 fork 使用 COW：父子进程最初共享物理页；原本可写的页清除 `PTE_W` 并设置软件位 `PTE_COW`，真正只读页面保持只读且不设置 COW。`copy_range()` 同时保留 `share == false` 的深复制路径，用于验证逐页分配、内容复制和页表空洞跳过逻辑。

发生 Store Page Fault 时，异常处理调用 `cow_resolve()`。若 COW 页仍有多个引用，就分配新页、复制内容并替换当前进程映射；若只剩当前进程引用，则直接清除 COW 位、恢复写权限。两条路径都会刷新对应 TLB。内核的 `copy_to_user()` 也逐页检查页表并主动分离 COW，避免内核虚拟地址直接写物理页而绕过只读 PTE。

---

### 4.3.4 关键代码

```c
if (clone_flags & CLONE_VM) {
    mm = oldmm;
} else {
    mm = mm_create();
    setup_pgdir(mm);
    lock_mm(oldmm);
    ret = dup_mmap(mm, oldmm);
    unlock_mm(oldmm);
}
mm_count_inc(mm);
proc->mm = mm;
proc->pgdir = PADDR(mm->pgdir);
```

```c
if (perm & PTE_W)
    perm = (perm & ~PTE_W) | PTE_COW;
page_insert(to, page, start, perm);
*src = pte_create(page2ppn(page), perm);
tlb_invalidate(from, start);
```

```c
if (page_ref(page) == 1) {
    *ptep = pte_create(page2ppn(page), perm);
    tlb_invalidate(mm->pgdir, va);
} else {
    struct Page *copy = alloc_page();
    memcpy(page2kva(copy), page2kva(page), PGSIZE);
    page_insert(mm->pgdir, copy, va, perm);
}
```

---

### 4.3.5 调用关系

```text
用户 fork()
    ↓
系统调用 sys_fork()
    ↓
do_fork()
    ├─ alloc_proc() / setup_kstack()
    ├─ copy_mm()
    │    ├─ CLONE_VM：共享 mm
    │    └─ 普通 fork：mm_create() → setup_pgdir()
    │                         ↓
    │                    dup_mmap()
    │                         ↓
    │                    copy_range()
    │                         ↓
    │                    建立 COW 映射
    ├─ copy_thread()
    └─ hash_proc() / set_links() / wakeup_proc()

用户写 COW 页
    ↓
Store Page Fault
    ↓
exception_handler()
    ↓
cow_resolve()
    ↓
复制共享页或恢复独占页写权限
    ↓
返回原指令重新执行
```

---

### 4.3.6 Prompt

完整 Prompt 见：

```text
report/prompt.md
```

---

### 4.3.7 测试与验证

在 WSL 中执行专项测试：

```bash
cd '/mnt/d/360MoveData/Users/huangyihao/Desktop/OS实验/lab5/nku-os/code'
python3 tools/test_function3.py
echo $?
```

测试在自动清理的工程副本中编译和启动 QEMU，实际结果如下：

```text
[Lab5 F3] eager copy and unmapped hole PASS
[Lab5 F3] fork tree/trapframe, COW split/exclusive/OOM/read-only PASS
[Lab5 F3] CLONE_VM, multiple forks and safe kernel writes PASS
[Lab5 F3] allocation rollback and process limit PASS
[Lab5 F3] page-table cleanup and baseline free-page count PASS
[Lab5 F3] real U-mode store fault/retry and parent isolation PASS
[Lab5 F3] real user fork syscall and both return values PASS
[Lab5 F3] do_wait status write preserves COW isolation PASS
[Lab5 F3] ALL TESTS PASS
```

专项测试返回码为 0，测试结果在终端显示，截图见第 4.5.2 节。测试覆盖深复制、未映射页空洞、父子关系和返回值、COW 引用计数、共享页分离、独占页恢复、内存不足原映射保持、只读页拒绝写入、`CLONE_VM`、多次 fork、失败回滚、页表释放以及真实 U 态写故障后的指令重试。

调试时，AI 生成的缺页分支沿用了旧版 `trapframe` 的字段名 `badvaddr`，导致编译失败。对照本实验的 `trap.h` 和 `SAVE_ALL` 后，改为从 `tf->tval` 读取故障地址。测试中的故障注入也由宽泛字符串替换改成匹配实际分配语句，保留原有内存自检。随后重新运行 QEMU，确认 U 态写缺页后从原指令继续执行。

合入 `42b53c9` 后，`exception_handler()` 保留 `ecall` 分发和 COW 缺页处理。上游的 `sys_fork()` 可直接调用现有 `do_fork()`。`do_wait()` 将退出码写回改为调用 `copy_to_user()`，由它分离 COW 页面并检查目标页是否可写。写回失败时保留子进程的回收记录。

合并后的专项测试使用真实的 `ecall → syscall() → sys_fork() → do_fork()` 路径，检查父进程得到子 PID、子进程现场的 a0 为 0，以及两者从同一条后续指令继续执行所需的 epc。退出码测试在副本里设置僵尸子进程状态，再调用实际 `do_wait()`，验证写回后父进程读到退出码，原共享物理页中的对应位置保持原值。

---

## 4.4 功能模块四：进程退出、让出与终止

**负责人：2411302-王乐之**

### 4.4.1 任务要求

本功能主要实现：

```text
do_exit()
do_yield()
do_kill()
```

主要文件：

```text
kern/process/proc.c
```

分别用于：

```text
do_exit()
→ 当前进程退出

do_yield()
→ 当前进程主动让出 CPU

do_kill()
→ 请求终止指定进程
```

---

### 4.4.2 主要涉及知识

- 进程退出；
- `PROC_ZOMBIE`；
- `wait`；
- 父子进程；
- `need_resched`；
- 进程状态；
- 资源回收；
- 调度。

---

### 4.4.3 实现过程

在 `proc.c` 的 Function 4 位置实现三个入口。`do_exit()` 在当前进程仍持有用户页表时，先切换到 `boot_pgdir_pa` 并刷新 TLB，然后清空 `current->mm`、`current->pgdir`。仅在 `mm_count_dec()` 降到零时执行 `exit_mmap()`、`put_pgdir()`、`mm_destroy()`，从而沿用已有 COW 和 `CLONE_VM` 的引用计数回收规则。进程转为 `PROC_ZOMBIE`，保存退出码并唤醒等待子进程的父进程；把每个子进程从原链表摘下，接到 `initproc->cptr` 链头，同时更新 `parent`、`optr`、`yptr`。已退出的孤儿会唤醒等待中的 init。最后调用 `schedule()`；PCB、内核栈和哈希链表均留给现有 `do_wait()` 回收。

`do_yield()` 只设置 `current->need_resched`；系统调用返回用户态时，`trap()` 检查该标记并调用 `schedule()`。`do_kill(pid)` 在关中断区查找 PID，拒绝无效 PID、僵尸、重复请求和 idle/init 系统进程；对有效目标设置 `PF_EXITING`，若其在可中断等待中则唤醒。目标下次从用户态 trap 返回时由现有路径执行 `do_exit(-E_KILLED)`。

---

### 4.4.4 关键代码

```c
write_csr(satp, ((uintptr_t)8 << 60) | (boot_pgdir_pa >> RISCV_PGSHIFT));
flush_tlb();
current->mm = NULL;
if (mm_count_dec(mm) == 0) {
    exit_mmap(mm);
    put_pgdir(mm);
    mm_destroy(mm);
}
current->state = PROC_ZOMBIE;
current->exit_code = error_code;
```

父子链表迁移和唤醒在关中断区进行；`do_kill()` 同样在该区完成状态检查和标记设置，避免检查后目标状态变化。

---

### 4.4.5 调用关系

`SYS_exit → sys_exit → do_exit → schedule`；`SYS_wait → do_wait → remove_links/put_kstack/kfree`；`SYS_yield → do_yield → trap 返回路径 → schedule`；`SYS_kill → do_kill → wakeup_proc → trap 返回路径 → do_exit`。时钟中断也设置 `need_resched`，使一直占用 CPU 的用户进程能被抢占。

---

### 4.4.6 Prompt

完整 Prompt 见：

```text
report/prompt.md
```

---

### 4.4.7 测试与验证

实际执行 `make clean`、`make -j4`、`make qemu`、`make grade`，并重新执行 `python3 tools/test_function3.py`。原始日志保存在 `report/`。使用本机已有的 QEMU 4.1.1；系统 QEMU 8.2.2 只能显示 OpenSBI，未进入该实验内核。COW 回归显示 `[Lab5 F3] ALL TESTS PASS`。官方评分及各进程用例的最终结果见第六节。

---

## 4.5 拓展任务

### 4.5.1 用户程序预加载与普通操作系统程序加载方式分析

**负责人：2412771-谭锦睿**

在完成 Function 2 的过程中，我注意到 Lab5 中的用户程序并不是等系统启动以后再从磁盘读取，而是在编译内核时就已经提前放进了内核镜像中。

例如 `user_main()` 中可以通过：

```text
KERNEL_EXECVE(hello)
```

直接取得 `hello` 用户程序对应的数据，然后交给：

```text
kernel_execve()
    ↓
do_execve()
    ↓
load_icode()
```

继续处理。

结合 Makefile 可以看出，`user/` 目录下的程序会先被编译成独立的 ELF 文件，之后在链接内核时作为二进制数据一起放进最终的 kernel 中。

所以这里需要区分两个过程：

```text
编译阶段
用户 ELF 被放进内核镜像

运行阶段
load_icode() 再把这个 ELF
真正加载到用户进程地址空间
```

也就是说，“预加载”并不是说用户程序一开始就已经位于自己的用户虚拟地址空间中，而只是它的 ELF 文件内容已经提前保存在内核镜像里。

真正运行用户程序时，`load_icode()` 还需要重新解析 ELF，并完成：

```text
建立 mm_struct
    ↓
建立 VMA
    ↓
分配和映射物理页
    ↓
加载代码段和数据段
    ↓
处理 BSS
    ↓
建立用户栈
    ↓
构造 TrapFrame
```

之后才能通过：

```text
RESTORE_ALL
    ↓
sret
```

进入用户态执行。

普通操作系统中的程序加载方式和这里不太一样。正常情况下，可执行程序一般保存在磁盘和文件系统中。执行程序时，内核需要先根据文件路径找到对应 ELF 文件，再从文件系统读取程序内容，然后建立地址空间并进行加载。

可以简单比较为：

```text
Lab5：

用户 ELF
    ↓
编译内核时提前嵌入 kernel
    ↓
运行时直接取得 ELF 数据
    ↓
load_icode()
```

而普通操作系统：

```text
可执行文件
    ↓
保存在文件系统
    ↓
exec 时查找并读取文件
    ↓
加载 ELF
```

我认为 Lab5 采用这种方式主要是因为当前实验还没有实现完整的文件系统。如果现在就按照普通操作系统的方式加载程序，还需要先完成磁盘、文件查找和文件读取等内容，会让本实验依赖后面的文件系统功能。

因此这里先把用户程序提前放进内核镜像，就可以把实验重点放在：

```text
用户进程创建
ELF 加载
用户地址空间建立
用户态切换
系统调用
```

这些 Lab5 本身需要学习的内容上。

通过这部分分析，我对“用户程序已经在内核镜像中”和“用户程序已经加载到用户地址空间中”这两个概念的区别更加清楚。前者发生在编译链接阶段，后者才真正发生在运行时的 `load_icode()` 中。

---

### 4.5.2 Copy on Write / Dirty COW

**负责人：2413581-黄奕浩**

#### 实现思路

COW 将 fork 时的“立即复制所有物理页”改为“先共享、写入时再复制”。本实现使用 RISC-V PTE 的软件保留位 `PTE_COW` 标记原本可写的私有页。父子 PTE 都清除 `PTE_W`，因此任一进程第一次写入都会触发 Store Page Fault。异常处理确认 VMA 允许写且 PTE 确实带有 COW 标记后才允许分离，普通只读页不会被升级为可写页。

#### 页面状态变化

```text
fork 前：父页 [W=1, COW=0, ref=1]
    ↓ fork
fork 后：父页、子页 [W=0, COW=1, ref=2]
    ↓ 子进程写入
子页：新物理页 [W=1, COW=0, ref=1]
父页：原物理页 [W=0, COW=1, ref=1]
    ↓ 父进程首次写入
父页：原物理页原地恢复 [W=1, COW=0, ref=1]
```

#### Dirty COW 分析与验证

Dirty COW（CVE-2016-5195）源于 Linux 在处理私有只读映射的写时复制时出现竞态。这个案例说明，内核写入路径也必须遵守用户映射的权限和私有性。uCore 的回归检查从合法的共享 COW 映射出发，调用 `copy_to_user()` 写入子进程，再断言父进程与另一子进程的页面保持原值。同时验证真正只读、未映射和越界地址都会被拒绝。Linux 漏洞背景参见 [Dirty COW 项目说明](https://dirtycow.ninja/)。

内核写用户内存时逐页检查 VMA 与 PTE，并在写入前分离 COW。分离过程在单核实验环境的关中断临界区内完成，包括检查引用计数、复制页面和替换 PTE。只读 VMA 与 COW 页使用不同标记，真正只读的页面保留原权限。

跨页写入分为准备和写入两步。`copy_to_user()` 先检查所有目标页、完成 COW 分离，再统一复制数据。若第二页缺失或分配失败，前面的页可能已完成 COW 分离，但目标字节均保留原值。QEMU 新增回归用例分别验证了第二页未映射、第二次 COW 分配失败，以及取消故障注入后重试成功。该回归验证的是 uCore 的跨页写入和父子页隔离，Linux Dirty COW 的竞态在本节作原理分析。

#### 修改文件与测试

用独立状态模型对照写入许可的判断。第一次检查时，版本 1 的映射为私有可写。提交时，模型给出版本 2 的映射，状态已变为共享只读。

| 判断方式 | 模型结果 |
| --- | --- |
| 只采用版本 1 的许可 | 错误地判定为允许写入 |
| 按提交时的版本和权限重新判断 | 拒绝写入，数据保持原值 |

![COW 写入许可失效的状态模型演示](figures/huangyihao-cow-state-model.png)

模型演示的是旧许可为何不能用于已经变化的状态。下面的 QEMU 截图提供 uCore 实际写入隔离和只读保护的测试证据。

主要修改 `kern/mm/mmu.h`、`kern/mm/pmm.c`、`kern/mm/vmm.[ch]`、`kern/process/proc.c` 和 `kern/trap/trap.c`。专项测试验证了 COW 共享与分离、分配失败回滚、只读保护、内核写入路径、真实 U 态 Store Page Fault、原指令重试和父子数据隔离，全部通过；测试输出见 4.3.7。

![Lab5 本地 QEMU 的 COW 状态转换与专项测试结果](figures/huangyihao-lab5-cow-test.png)

图中 fork 后父子共享同一物理页，引用计数为 2，两条映射均为 `W=0, COW=1`。子进程分离后写入 `0x31`，父进程仍读到 `0x21`。父进程之后写入时复用原物理页，恢复为 `W=1, COW=0`。真正只读的页拒绝写入，仍保留 `0x42`。随后通过了真实 U 态写缺页重试和 `do_wait()` 写回隔离检查，终端显示 `ALL TESTS PASS`。这些输出记录的是本地 uCore 的 COW 状态转换与写入保护验证。

---

### 4.5.3 GDB 调试系统调用及返回

**负责人：2411302-王乐之**

在 WSL 中用 `make QEMU=/home/wlz/.local/opt/qemu-4.1.1/bin/qemu-system-riscv64 debug` 启动暂停的 QEMU，另一个终端执行 `make gdb < ../report/gdb-getpid.gdb > ../report/gdb-getpid.log 2>&1`。脚本先在物理入口 `0x80200000` 停下，再在 GCC 9 编译的用户封装 `ecall` 地址 `0x8000a2` 设置条件 `$a0 == 18`（`SYS_getpid`），随后依次停在 `__alltraps`、`exception_handler`、`sys_getpid`、`__trapret` 以及用户返回地址 `0x8000a6`。日志是真实 GDB 输出；断点和观察命令完整保存在 `report/gdb-getpid.gdb`。

在用户 `ecall` 处，`a0=0x12` 即系统调用号 18；其余 `a1~a5` 是封装按约定装载的参数槽，`getpid()` 不使用它们。`__alltraps` 入口的 `scause=8` 表示 U Mode 的环境调用，`sepc=0x8000a2` 指向尚未执行完的 `ecall`，`sp=0x7fffff50` 为用户栈，`sscratch=0xffffffffc04a2000` 保存内核栈顶。`SAVE_ALL` 交换栈指针、在内核栈上构造 36 个寄存器槽位的 TrapFrame，并清空 `sscratch`；到 `exception_handler` 时 `sp=0xffffffffc04a1ec0`、`sscratch=0`，TrapFrame 中保留 `gpr.sp=0x7fffff50`、`gpr.a0=18`、`cause=8`。

`exception_handler()` 将 TrapFrame 的 `epc` 从 `0x8000a2` 加 4 到 `0x8000a6`，因为 `ecall` 是 4 字节指令，返回后必须执行下一条指令，避免重复调用。`syscall()` 依据保存的 `gpr.a0` 分发到 `sys_getpid()`；GDB 的 `finish` 显示函数返回 2，即当前进程 PID。`__trapret` 前 TrapFrame 的 `gpr.a0=2`、`epc=0x8000a6`。陷入时 `sstatus.SPP=0` 表示来自 U Mode，`SPIE=1` 保存原中断使能；`RESTORE_ALL` 重新写入保存的 `sstatus`、`sepc` 和各通用寄存器，恢复用户 `sp`，`sret` 按 SPP 回到 U Mode，并按 SPIE 恢复中断使能。用户返回断点实测 `pc=0x8000a6`、`sp=0x7fffff50`、`a0=2`。该位置 GDB 远程目标无法读取 S 态 CSR，日志中显示相应的 remote failure，不影响前述 S 态观察。

在 WSLg 的 Zutty 终端运行真实 `make gdb` 会话，用 `xwd` 捕获窗口，再仅进行 XWD 到 PNG 的格式转换。下列三张均为真实断点截图；复现脚本见 `report/gdb-shot-*.gdb`，原始寄存器日志见 `report/gdb-getpid.log`。

![用户态 getpid ecall 断点](figures/wanglezhi-getpid-ecall.png)

![__alltraps 与 SAVE_ALL 后的 TrapFrame](figures/wanglezhi-getpid-trap.png)

![__trapret 和 sret 后用户返回断点](figures/wanglezhi-getpid-return.png)

---

# 五、关键知识理解

## 5.1 用户态与内核态

待学习和实验完成后补充。

重点包括：

```text
U Mode
S Mode
特权级
ecall
sret
```

---

## 5.2 系统调用

待学习和实验完成后补充。

重点流程：

```text
用户程序
    ↓
系统调用封装
    ↓
ecall
    ↓
Trap
    ↓
syscall()
    ↓
具体系统调用
```

---

## 5.3 TrapFrame 与用户态返回

待学习和实验完成后补充。

重点包括：

```text
TrapFrame
sepc
sstatus
sscratch
sp
RESTORE_ALL
sret
```

---

## 5.4 用户进程地址空间

待学习和实验完成后补充。

主要关系：

```text
proc_struct
    ↓
mm_struct
    ↓
vma_struct
    ↓
页表
    ↓
PTE
    ↓
Page
```

---

## 5.5 ELF 程序加载

待学习和实验完成后补充。

重点包括：

```text
ELF Header
Program Header
代码段
数据段
BSS
用户栈
程序入口
```

---

## 5.6 fork

fork 建立子进程控制块和内核栈，并通过子进程 TrapFrame 的 a0 实现返回 0。父进程得到子 PID。普通 fork 提供各自独立的内存视图，COW 将物理页复制延迟到发生写入时。

---

## 5.7 exec

待学习和实验完成后补充。

---

## 5.8 exit 与 wait

`exit` 是两阶段回收。`do_exit()` 立即释放当前进程拥有的用户地址空间，按 `mm_count` 决定是否真正释放共享映射和 COW 页；之后只保留退出码、PCB 和内核栈，将状态改为 `PROC_ZOMBIE`，通知父进程。父进程的 `do_wait()` 可以指定 PID 或等待任一子进程：找不到子进程返回 `-E_BAD_PROC`，有存活子进程则进入 `WT_CHILD` 睡眠，发现僵尸后先将退出码通过 `copy_to_user()` 写给父进程（该路径也处理 COW），然后从 PID 哈希表及父子链表移除，最后释放子进程内核栈和 PCB。父进程提前退出时，子进程改由 init 接管；它们后续退出仍能被回收。

---

## 5.9 Copy on Write

COW 把进程的逻辑写权限与 PTE 的当前写权限分开。写缺页时，内核结合 VMA、COW 标记和引用计数，决定复制物理页或恢复独占页的写权限。

---

# 六、测试与验证

## 6.1 编译验证

在本项目 `code/` 实际执行 `make clean` 和 `make -j4`，最终链接并生成 `bin/ucore.img`；混合编译日志见 `report/make-clean.log`、`report/make-build.log`。首次链接暴露 `print_pgdir()` 缺少定义，补充实际 Sv39 用户页表遍历后通过。编译仍有原有 `testbss.c` 越界用例警告，不影响镜像生成。

---

## 6.2 QEMU 运行验证

本机 QEMU 8.2.2 的 `make qemu` 只显示 OpenSBI，未进入内核；改用本机已有 QEMU 4.1.1 执行 `make QEMU=/home/wlz/.local/opt/qemu-4.1.1/bin/qemu-system-riscv64 qemu` 后，观察到 `hello pass.`、`all user-mode processes have quit.`、`init check memory pass.`。通过 `timeout` 停止持续运行的监视器，混合编译的原始输出见 `report/qemu.log`。时钟中断补上 `need_resched`，使 `spin` 可被抢占；init 回收完用户进程后进入监视器，保持系统进程存活。监视器在串口无输入时退出，避免反复打印 `K>`，init 随后留在调度循环。无法恢复的用户读/取指缺页改为进程退出，避免重复触发同一故障。

---

## 6.3 官方测试

复现命令（首次先准备本地 GCC 9；交叉汇编器仍使用系统 RISC-V binutils）：

```bash
./code/tools/setup-gcc9-local.sh
export LAB5_GCC9_ROOT="$(pwd)/.toolchains/gcc9/root"
cd code
make clean
make -j4 USER_CC=tools/gcc9-user.sh
make USER_CC=tools/gcc9-user.sh QEMU=/home/wlz/.local/opt/qemu-4.1.1/bin/qemu-system-riscv64 grade
```

原版 `user/divzero.c` 保持不变。GCC 9 编译的 `report/divzero-disasm.log` 含真实 `divw` 指令，可与最终评分交叉核对。

使用 GCC 13 编译内核、GCC 9 编译用户程序，并使用 QEMU 4.1.1，实际运行完整 `make grade`，日志见 `report/grade.log`，**Total Score: 130/130**。`badsegment`、`divzero`、`softint`、`faultread`、`faultreadkernel`、`hello`、`testbss`、`pgdir`、`yield`、`badarg`、`exit`、`spin`、`forktest` 均为 OK。最初 GCC 13 对原版 `1 / zero` 生成的代码不含除法指令，导致 `divzero` 输出 0。GCC 9 对同一原版文件生成 `divw`，QEMU 实际运行得到评分预期的 -1。此次纠正撤销了先前对测试文件的改写；没有修改评分脚本或断言。Makefile 增加 `USER_CC` 供用户程序选择编译器，内核继续使用原交叉编译器。GCC 9 从 Ubuntu 软件源下载并解压到本项目 `.toolchains/gcc9/`，未纳入 Git；以 `USER_CC="<GCC 9 可执行文件> -B<其 cc1 与交叉 as 所在目录>"` 传给 `make` 即可复现。评分脚本调用无 ELF 的 GDB 时需预先设置 RISC-V 架构，因此 Makefile 在缺少交叉 GDB 时使用 `tools/riscv-gdb.sh` 包装 `gdb-multiarch`，不改变评分逻辑。

---

## 6.4 拓展任务验证

### 用户程序预加载分析

结合本实验的 Makefile、`user_main()`、`KERNEL_EXECVE`、`kernel_execve()` 和 `load_icode()`，确认了 Lab5 中用户程序的基本加载方式。

用户程序首先在编译阶段生成 ELF，并在链接内核时作为二进制数据放进 kernel。系统运行后，`user_main()` 通过 `KERNEL_EXECVE` 取得对应程序的数据，再由 `kernel_execve()`、`do_execve()` 和 `load_icode()` 建立真正的用户地址空间并加载程序。

因此 Lab5 中“用户程序提前进入内核镜像”和“程序真正进入用户地址空间”是两个不同阶段。

和普通操作系统相比，本实验省略了从文件系统查找和读取 ELF 的步骤，主要是为了在还没有实现完整文件系统的情况下，先学习用户进程、ELF 加载和用户态切换机制。

### Copy on Write / Dirty COW

专项测试通过真实 U 态写缺页、指令重试、父子页面隔离与内核写入保护检查，见 4.5.2。

本次修改后重新运行 `python3 tools/test_function3.py`，末行实际输出 `[Lab5 F3] ALL TESTS PASS`，日志见 `report/function3.log`。另以 `make build-waitkill`、`make build-forktree` 生成对应镜像并在 QEMU 4.1.1 中运行：前者输出 `kill parent ok.`、`kill child1 ok.`，后者输出多层进程编号并完成 `init check memory pass.`，日志分别见 `report/waitkill.log`、`report/forktree.log`。

### GDB 系统调用调试

真实 `getpid()` 跟踪已完成，执行命令、寄存器和 TrapFrame 数值见 4.5.3；原始日志为 `report/gdb-getpid.log`，三张真实终端截图已保存至 `report/figures/`。

---

# 七、实验结果

实际 GDB 跟踪确认用户 `a0=18` 的 `ecall` 进入内核，`scause=8`，用户栈切换到内核栈，`sys_getpid()` 返回 PID 2，`sret` 后用户 PC 到 `0x8000a6` 且 `a0=2`。QEMU 的 `hello` 完成加载与退出；官方 `exit`、`yield`、`spin`、`forktest` 等全部为 OK，COW 专项回归全部通过。手动 `waitkill` 观察到 `kill parent ok.`、`kill child1 ok.`，`forktree` 产生多层进程并最终打印 `init check memory pass.`，未见进程恐慌。原测试文件不变时官方最终 **130/130**；三张真实 GDB 截图见 4.5.3。

---

# 八、实验总结

本次进程控制实现使用户进程能够通过 `exit` 释放地址空间、通过 `wait` 回收僵尸 PCB、通过 `yield` 主动让出 CPU，并通过 `kill` 请求目标在安全的 trap 返回路径退出。实现中最关键的是先切回内核页表再释放可能被 COW 共享的用户页，以及在父进程退出时保持 init 接管链表的一致性。集成验证同时补齐了页表诊断、时钟抢占、用户读缺页终止和 init 收尾行为；各改动均由实际构建或运行问题触发。GDB 跟踪把用户封装、TrapFrame、系统调用分发与 `sret` 串成了可核对的完整路径。恢复原版测试文件并改用 GCC 9 编译用户程序后，真实硬件除法测试和官方评分均通过；实验截图由真实终端抓取并保存。
