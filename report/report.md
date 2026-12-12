# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
| --- | --- |
| 实验名称 | Lab5：用户程序 |
| 小组成员 | 2412771-谭锦睿、2413581-黄奕浩、2411302-王乐之 |
| 完成日期 | 2026-12-04（报告补充） |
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
- [x] 三终端双重 GDB 系统调用调试（uCore 与 QEMU）
- [x] 完成实验代码整合
- [x] 完成编译验证
- [x] 完成 QEMU 运行验证
- [x] 完成官方测试（130/130，见 6.3）
- [x] 整理实验报告
- [x] 补充 GDB 调试截图
- [x] 整理实际使用的 Prompt

### 报告分工

| 成员 | 报告负责内容 |
| --- | --- |
| 2412771-谭锦睿 | 用户态系统调用、第一个用户进程创建与加载、用户程序预加载方式分析 |
| 2413581-黄奕浩 | 用户进程复制、Copy on Write / Dirty COW |
| 2411302-王乐之 | 进程退出、让出与终止、GDB 系统调用调试 |
| 三人共同完成 | 实验整体逻辑、测试记录、实验结果和最终报告整理 |

实际使用的提示词统一记录于 `report/prompt.md`。实验测试的关键输出、GDB 寄存器数据及结果分析均直接记录在正文中，图片统一存放于 `report/figures/`，阅读报告不需要额外的运行日志或截图生成脚本。

---

# 一、实验目的

Lab5 在前面物理内存管理、虚拟内存、Trap 机制以及内核线程管理的基础上进一步加入用户进程，使用户程序能够运行在用户态，并通过系统调用请求内核提供服务。

本实验的主要任务是完成用户态系统调用、第一个用户进程的创建与装载、用户进程复制以及退出、等待和调度相关功能。在此基础上，分析 ELF 装载与地址空间管理，完成 COW 拓展验证，并通过双重 GDB 理解系统调用过程中硬件与内核软件的配合。

---

# 二、实验环境

## 2.1 系统与开发环境

| 项目 | 环境 |
| --- | --- |
| 主机环境 | Windows + WSL2 Ubuntu 24.04 |
| 目标架构 | RISC-V 64 |
| 本机 GCC | Ubuntu GCC 13.3.0 |
| RISC-V 交叉编译工具链 | SiFive GCC-Metal 10.2.0（`riscv64-unknown-elf-gcc`） |
| 虚拟机 | QEMU |
| 固件 | OpenSBI |
| 调试工具 | SiFive RISC-V GDB 10.1；宿主机 GDB（版本未单独记录） |
| GDB 专项调试环境 | SiFive GCC-Metal 10.2.0；带调试符号的 QEMU 4.1.1；OpenSBI v0.4 |
| 版本管理 | Git |
| 实验分支 | `lab5` |

## 2.2 AI 工具

| 成员 | AI 工具 | 用途 |
| --- | --- | --- |
| 2412771-谭锦睿 | ChatGPT / Codex | 系统调用、用户进程创建与程序加载的理解、实现和检查辅助 |
| 2413581-黄奕浩 | ChatGPT / Codex | 用户进程复制及拓展任务实现辅助 |
| 2411302-王乐之 | ChatGPT / Codex | 进程控制及 GDB 调试辅助 |

相关提示词见 `report/prompt.md`。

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

本模块建立用户程序请求内核服务的通路，主要修改 `kern/trap/trap.c` 和 `kern/syscall/syscall.c`，并参考 `libs/unistd.h`、`user/libs/syscall.c` 中的系统调用约定。

需要实现 `exception_handler()`、`syscall()` 以及 exit、fork、wait、exec、yield、kill、getpid、putc、pgdir 对应的九个 `sys_xxx()` 包装函数。

### 4.1.2 主要涉及知识

U/S 特权级、`ecall`、TrapFrame、系统调用分发、寄存器传参、用户地址检查和 `sret`。

### 4.1.3 实现过程

`user/libs/syscall.c` 使用 `a0` 传递系统调用号，使用 `a1` 至 `a5` 传递最多五个参数，并从 `a0` 取回返回值。

`exception_handler()` 遇到 `CAUSE_USER_ECALL` 时，先将 `epc` 增加 4，再调用 `syscall()`。RISC-V 的 `ecall` 为 4 字节指令，因此返回用户态后会从其下一条指令继续执行。非法指令和断点原有的变长指令推进逻辑保持不变。

`syscall()` 从 `current->tf` 取得 TrapFrame，读取 `a0`，并将 `a1` 至 `a5` 保存为参数数组。只有系统调用号在分发表范围内且对应函数指针非空时才调用 `sys_xxx()`；否则返回 `-E_INVAL`。最终结果写回 `tf->gpr.a0`。

各包装函数的实际参数传递为：

- `sys_exit(error_code)` 调用 `do_exit(error_code)`；
- `sys_fork()` 调用 `do_fork(0, current->tf->gpr.sp, current->tf)`；
- `sys_wait(pid, code_store)` 检查非空的可写 `code_store` 后调用 `do_wait()`；
- `sys_exec(name, len, binary, size)` 检查名称和程序数据的可读区间后调用 `do_execve()`；
- `sys_yield()` 和 `sys_kill(pid)` 分别调用 `do_yield()` 和 `do_kill()`；
- `sys_getpid()` 返回 `current->pid`；
- `sys_putc(c)` 调用 `cputchar(c)`；
- `sys_pgdir()` 调用工程已声明的 `print_pgdir()`。

当前 `user/libs/syscall.c` 尚没有 `SYS_exec` 的用户封装；Function 1 按当前 `do_execve(const char *, size_t, unsigned char *, size_t)` 的真实声明完成了 `a1` 至 `a4` 的内核分发布局。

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

### 4.1.5 测试与验证

整合后，系统调用相关官方用例均通过。GDB 对 `getpid()` 的跟踪验证了调用号传递、内核分发及返回值恢复，详见 4.5.3。

---

## 4.2 功能模块二：创建并加载第一个用户进程

**负责人：2412771-谭锦睿**

### 4.2.1 任务要求

本模块在 Lab4 内核线程的基础上建立第一个用户进程，使其具备独立的用户地址空间并能够进入 U Mode。

主要修改 `kern/process/proc.c`，涉及 `alloc_proc()`、`kernel_thread()`、`init_main()`、`user_main()`、`kernel_execve()`、`do_execve()`、`load_icode()` 和 `do_wait()`。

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

`do_wait()` 依赖 Function 3 中的 `set_links()` 维护父子及兄弟关系，二者配合完成子进程的查找与回收。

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

`user_main()` 使用 starter 提供的用户程序嵌入符号。普通构建时执行 `KERNEL_EXECVE(hello)`；grade 通过 `TEST`、`TESTSTART` 和 `TESTSIZE` 指定程序时，执行 `KERNEL_EXECVE2(TEST, TESTSTART, TESTSIZE)`。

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

`do_wait()` 先检查非空 `code_store` 是否为可写用户区间。整合后使用 `copy_to_user()` 写回退出码，避免绕过 COW 页的写入保护。`pid != 0` 时只接受属于当前进程的指定子进程；`pid == 0` 时沿 `cptr/optr` 查找任意子进程。

对 `PROC_ZOMBIE` 子进程，先取退出码，在关中断区间用 `unhash_proc()` 和 `remove_links()` 移除进程，再用 `put_kstack()` 和 `kfree()` 回收资源。如果子进程仍在运行，父进程进入 `PROC_SLEEPING/WT_CHILD` 并调用 `schedule()`，醒来后重新检查。

### 4.2.10 初始化与模块衔接

`alloc_proc()` 在 Lab4 基础上初始化 `wait_state`、`cptr`、`optr`、`yptr` 等字段。`kernel_thread()` 构造的 TrapFrame 保持 `SPP=1`，因此内核线程首次运行时仍处于 S Mode。

`proc_init()` 建立 initproc，随后由 `init_main()` 创建执行 `user_main()` 的线程。程序装载后，当前进程获得新的用户地址空间和用户态 TrapFrame，再通过统一的 Trap 返回路径进入 U Mode。这里复用了 Lab4 的进程创建和调度机制，没有为用户进程另设调度框架。

### 4.2.11 关键代码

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

### 4.2.12 测试与验证

整合后，`hello`、`testbss`、`exit` 等用例均通过，用户程序加载、BSS 初始化、用户态执行及退出回收能够正常配合。最终评分见 6.3。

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

### 4.3.2 主要涉及知识

`fork()`、父子进程关系、地址空间复制、TrapFrame、页表权限、引用计数和 COW。

### 4.3.3 实现过程

`do_fork()` 先检查进程数量和参数，再依次申请 PCB、分配内核栈、调用 `copy_mm()` 准备地址空间，并由 `copy_thread()` 在子进程内核栈顶复制 TrapFrame。准备成功后，函数在关闭中断的临界区内分配 PID、加入哈希表，并调用 `set_links()` 同时维护全局进程链表和父子、兄弟关系，最后将子进程唤醒。父进程得到子 PID，子进程 TrapFrame 中的 a0 被置为 0，符合 fork 的两种返回语义。

`copy_mm()` 将三种情况分开处理：内核线程没有用户 mm，直接保持为空；`CLONE_VM` 共享父进程 mm 并增加引用计数；普通用户进程创建新的 mm 和根页表，在锁定父 mm 后调用 `dup_mmap()`。复制失败时依次撤销已建立的映射、页表和 mm，避免产生半初始化的子进程。

`dup_mmap()` 按父进程 VMA 链表的顺序复制起止地址和访问权限，再对每个区间调用 `copy_range()`。默认 fork 使用 COW：父子进程最初共享物理页；原本可写的页清除 `PTE_W` 并设置软件位 `PTE_COW`，真正只读页面保持只读且不设置 COW。`copy_range()` 同时保留 `share == false` 的深复制路径，用于验证逐页分配、内容复制和页表空洞跳过逻辑。

发生 Store Page Fault 时，异常处理调用 `cow_resolve()`。若 COW 页仍有多个引用，就分配新页、复制内容并替换当前进程映射；若只剩当前进程引用，则直接清除 COW 位、恢复写权限。两条路径都会刷新对应 TLB。内核的 `copy_to_user()` 也逐页检查页表并主动分离 COW，避免内核虚拟地址直接写物理页而绕过只读 PTE。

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

### 4.3.6 测试与验证

小组集成阶段在 `code/` 目录执行专项测试：

```bash
python3 tools/test_function3.py
```

测试在独立工程副本中编译并运行 QEMU。主要输出如下：

```text
[Lab5 F3] eager copy and unmapped hole PASS
[COW demo] After fork: same page, refs=2, parent W=0 COW=1, child W=0 COW=1
[COW demo] After child write: separate pages, parent=0x21, child=0x31
[COW demo] Parent writes next: same frame, refs=1, W=1 COW=0
[COW demo] Read-only write rejected: page still holds 0x42
[COW demo] Cross-page write with unmapped second page leaves first byte unchanged PASS
[Lab5 F3] fork tree/trapframe, COW split/exclusive/OOM/read-only PASS
[Lab5 F3] CLONE_VM, multiple forks and safe kernel writes PASS
[COW demo] Cross-page COW allocation failure preserves data; retry succeeds PASS
[Lab5 F3] allocation rollback and process limit PASS
[Lab5 F3] page-table cleanup and baseline free-page count PASS
[Lab5 F3] real U-mode store fault/retry and parent isolation PASS
[Lab5 F3] real user fork syscall and both return values PASS
[Lab5 F3] do_wait status write preserves COW isolation PASS
[Lab5 F3] ALL TESTS PASS
```

测试覆盖了深复制、未映射页、进程树、fork 返回值、共享地址空间、COW 分离、内存不足时的回滚和页表回收。真实用户态写缺页测试还验证了处理完成后可以重新执行原指令。

缺页处理通过 `tf->tval` 获取发生故障的虚拟地址。模块整合后，`do_wait()` 使用 `copy_to_user()` 写回退出码，保证内核写入也遵守 COW 隔离规则；写回失败时不提前回收子进程。专项输出中的 `do_wait status write preserves COW isolation PASS` 对应这一检查。

此外，小组通过 `make build-forktree` 构建进程树测试镜像并运行，得到以下部分输出：

```text
kernel_execve: pid = 2, name = "forktree".
0002: I am ''
0004: I am '1'
0003: I am '0'
0008: I am '01'
0007: I am '00'
0006: I am '11'
0005: I am '10'
0010: I am '101'
...
0012: I am '1011'
0011: I am '1010'
all user-mode processes have quit.
init check memory pass.
```

完整输出包含从空字符串到长度为 4 的二进制路径，共 31 个用户进程标识。所有用户进程结束后，init 的内存检查通过，说明该测试中的多层子进程创建和回收能够正常完成。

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

### 4.4.2 主要涉及知识

进程退出、僵尸进程、资源回收、孤儿进程接管、`need_resched` 和调度。

### 4.4.3 实现过程

在 `proc.c` 的 Function 4 位置实现三个入口。`do_exit()` 在当前进程仍持有用户页表时，先切换到 `boot_pgdir_pa` 并刷新 TLB，然后清空 `current->mm`，并将 `current->pgdir` 恢复为内核启动页表物理地址。仅在 `mm_count_dec()` 降到零时执行 `exit_mmap()`、`put_pgdir()`、`mm_destroy()`，从而沿用已有 COW 和 `CLONE_VM` 的引用计数回收规则。进程转为 `PROC_ZOMBIE`，保存退出码并唤醒等待子进程的父进程；把每个子进程从原链表摘下，接到 `initproc->cptr` 链头，同时更新 `parent`、`optr`、`yptr`。已退出的孤儿会唤醒等待中的 init。最后调用 `schedule()`；PCB、内核栈和哈希链表均留给现有 `do_wait()` 回收。

`do_yield()` 只设置 `current->need_resched`；系统调用返回用户态时，`trap()` 检查该标记并调用 `schedule()`。`do_kill(pid)` 在关中断区查找 PID，拒绝无效 PID、僵尸、重复请求和 idle/init 系统进程；对有效目标设置 `PF_EXITING`，若其在可中断等待中则唤醒。目标下次从用户态 trap 返回时由现有路径执行 `do_exit(-E_KILLED)`。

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

### 4.4.5 调用关系

`SYS_exit → sys_exit → do_exit → schedule`；`SYS_wait → do_wait → remove_links/put_kstack/kfree`；`SYS_yield → do_yield → trap 返回路径 → schedule`；`SYS_kill → do_kill → wakeup_proc → trap 返回路径 → do_exit`。时钟中断也设置 `need_resched`，使一直占用 CPU 的用户进程能被抢占。

### 4.4.6 测试与验证

最终官方测试中的 `exit`、`yield`、`spin` 和 `forktest` 均通过。小组集成阶段还通过 `make build-waitkill` 构建测试镜像，在 QEMU 中运行，关键输出为：

```text
kernel_execve: pid = 2, name = "waitkill".
wait child 1.
child 2.
child 1.
kill parent ok.
kill child1 ok.
all user-mode processes have quit.
init check memory pass.
```

`kill parent ok.` 和 `kill child1 ok.` 表明该用例中的父进程和子进程终止操作成功。随后所有用户进程退出，init 内存检查通过。进程终止、孤儿接管和等待回收之间的配合得到进一步验证。

---

## 4.5 拓展任务

### 4.5.1 用户程序预加载与普通操作系统程序加载方式分析

**负责人：2412771-谭锦睿**

在 Lab5 中，用户程序并不是系统启动后再从磁盘读取的。结合 Makefile 和 `user_main()` 可以看出，用户程序先被编译成独立 ELF 文件，再在链接内核时作为二进制数据嵌入内核镜像。`KERNEL_EXECVE(hello)` 利用嵌入符号取得程序数据的地址和大小，并交给 `kernel_execve()`。

这里需要区分两个阶段：

```text
构建阶段：用户 ELF → 嵌入内核镜像
运行阶段：kernel_execve() → do_execve() → load_icode()
```

前者只是把 ELF 文件内容提前保存在内核中，并没有为用户进程建立地址空间。后者才根据 ELF 的 Program Header 建立 VMA、分配物理页、加载代码和数据、清零 BSS，并建立用户栈及 TrapFrame。最后通过 `sret` 进入用户态。

普通操作系统一般在执行 `exec` 时通过文件系统查找可执行文件，读取 ELF 头并建立相应映射，部分页面还可以在访问时按需装入。与 Lab5 相比，主要区别是程序映像的来源，而不是是否需要建立用户地址空间。

Lab5 尚未实现完整文件系统，因此采用预先嵌入程序的方式，可以减少磁盘和文件系统相关依赖，将重点放在 ELF 装载、进程管理、用户态切换和系统调用上。其不足是运行的程序受构建时嵌入内容限制，不如文件系统加载方式灵活。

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

Dirty COW（CVE-2016-5195）是 Linux 私有只读内存映射的写时复制处理中的竞态条件漏洞。这个案例说明，内核写入路径也必须遵守用户映射的权限和私有性。uCore 的回归检查从合法的共享 COW 映射出发，调用 `copy_to_user()` 写入子进程，再断言父进程与另一子进程的页面保持原值。同时验证真正只读、未映射和越界地址都会被拒绝。Linux 漏洞背景参见 [Dirty COW 项目说明](https://dirtycow.ninja/)。

内核写用户内存时逐页检查 VMA 与 PTE，并在写入前分离 COW。分离过程在单核实验环境的关中断临界区内完成，包括检查引用计数、复制页面和替换 PTE。只读 VMA 与 COW 页使用不同标记，真正只读的页面保留原权限。

跨页写入分为准备和写入两步。`copy_to_user()` 先检查所有目标页、完成 COW 分离，再统一复制数据。若第二页缺失或分配失败，前面的页可能已完成 COW 分离，但目标字节均保留原值。QEMU 新增回归用例分别验证了第二页未映射、第二次 COW 分配失败，以及取消故障注入后重试成功。该回归验证的是 uCore 的跨页写入和父子页隔离，Linux Dirty COW 的竞态在本节作原理分析。

#### 修改文件与测试

用独立状态模型对照写入许可的判断。第一次检查时，版本 1 的映射为私有可写。提交时，模型给出版本 2 的映射，状态已变为共享只读。

| 判断方式 | 模型结果 |
| --- | --- |
| 只采用版本 1 的许可 | 错误地判定为允许写入 |
| 按提交时的版本和权限重新判断 | 拒绝写入，数据保持原值 |

![COW 写入许可失效的状态模型演示](figures/huangyihao-cow-state-model.png)

模型用于说明旧许可为何不能用于已经变化的状态，并非 Linux 漏洞的实际复现。

主要修改 `kern/mm/mmu.h`、`kern/mm/pmm.c`、`kern/mm/vmm.[ch]`、`kern/process/proc.c` 和 `kern/trap/trap.c`。专项测试验证了 COW 共享与分离、分配失败回滚、只读保护、内核写入路径、真实 U 态 Store Page Fault、原指令重试和父子数据隔离，全部通过；测试输出见 4.3.6。

![Lab5 本地 QEMU 的 COW 状态转换与专项测试结果](figures/huangyihao-lab5-cow-test.png)

专项测试输出显示，fork 后父子共享同一物理页，引用计数为 2，两条映射均为 `W=0, COW=1`。子进程分离后写入 `0x31`，父进程仍读到 `0x21`。父进程之后写入时复用原物理页，恢复为 `W=1, COW=0`。真正只读的页拒绝写入，仍保留 `0x42`。随后通过了真实 U 态写缺页重试和 `do_wait()` 写回隔离检查，终端显示 `ALL TESTS PASS`。这些输出记录的是本地 uCore 的 COW 状态转换与写入保护验证。

### 4.5.3 双重 GDB 调试系统调用及返回

**分工负责人：2411302-王乐之（原分工）；本节实测记录由谭锦睿补充。**

本节选取 `hello` 程序中的 `getpid()` 系统调用，在 GCC 10.2.0 和 QEMU 4.1.1 环境下进行三终端双重 GDB 调试，从 uCore 和 QEMU 两个层面观察异常进入、现场保存、系统调用处理及异常返回。以下按系统调用的执行顺序分析关键代码和实测结果。

#### （1）调试环境及断点设置

三个终端各自承担不同任务：A 运行 QEMU 并显示内核输出，B 使用 RISC-V GDB 调试客户机，C 使用宿主机 GDB 附加 QEMU 进程，查看模拟 CPU 状态和 QEMU 的 C 代码。A、B 均在 `code/` 下执行。

```bash
# A：使用带调试符号的 QEMU 启动已有 hello 镜像
make debug QEMU="$HOME/src/qemu-4.1.1/build-debug/riscv64-softmmu/qemu-system-riscv64 -L $HOME/opt/qemu-4.1.1/share/qemu"
# B：连接客户机调试接口
make gdb
# C：查询实际 QEMU 进程，再将 PID 替换成查询所得数字
pgrep -af qemu-system-riscv64
sudo gdb -q -p PID
```

`make debug` 使用 `-s -S` 开启 1234 端口并暂停虚拟 CPU。B 加载内核符号后，补充用户 ELF 符号；C 附加的是 QEMU 本身而非 `make` 进程。两个 GDB 控制的对象不同：B 暂停客体 CPU 时 QEMU 仍可处理调试请求，而 C 暂停 QEMU 时，B 的远程请求可能无法得到响应。因此，在恢复任何一侧运行前，应先确认下一处断点已经设置成功。

```gdb
# B
set pagination off
set remotetimeout unlimited
add-symbol-file obj/__user_hello.out
tbreak *0x8000a2 if $a0 == 18
```

宿主机侧使用 `riscv_cpu_do_interrupt` 和 `helper_sret` 捕获异常进入和返回。客户机侧依次观察 `__alltraps`、SAVE_ALL 结束位置、内核 `syscall()`、`sys_getpid()`、`__trapret` 和用户返回地址。`tbreak` / `thbreak` 为临时断点，命中一次后自动删除；`thbreak` 使用硬件断点接口，不依赖改写目标指令。

#### （2）用户态 ecall 执行前

B 命中条件断点后，保存原 PC 和用户栈指针，并查看反汇编和参数寄存器：

```gdb
set $user_pc = $pc
set $user_sp = $sp
x/8i $pc
info registers pc sp a0 a1 a2 a3 a4 a5
monitor info registers
```

![用户态 ecall 执行前的反汇编与寄存器](figures/01_ecall_before.png)

*图 4.5.3-1：getpid 调用前的用户现场。*

PC 为 `0x8000a2`，当前指令为 `ecall`；sp 为 `0x7fffff50`，a0 为 `0x12`（18），即 `SYS_getpid`。a1 至 a5 虽然含有数据，但 getpid 不需要参数，内核包装函数不会使用这些参数槽。下一条指令位于 `0x8000a6`，用于保存返回值 a0，之后恢复用户库函数的栈空间。

![ecall 前的 QEMU Monitor 寄存器输出](figures/01_ecall_csr.png)

*图 4.5.3-2：异常发生前的 CSR 配置。*

Monitor 输出中的 `medeleg=0xb109`，其第 8 位为 1，说明来自 U Mode 的环境调用异常被委托给 S Mode。此时 `mstatus=0x8000000000046002`。由于本次远程 GDB 读取部分 S 态 CSR 时返回 E14，后续改用宿主 GDB 中的 CPU 状态结构体观察这些寄存器。

#### （3）QEMU 处理 ecall 与异常进入

在 C 中设置条件临时断点，避免 hello 输出字符时的其他系统调用干扰。C 恢复运行后，B 继续执行 ecall，随后 C 命中断点：

```gdb
tbreak riscv_cpu_do_interrupt if ((RISCVCPU *)cs)->env.pc == 0x8000a2 && ((RISCVCPU *)cs)->env.gpr[10] == 18
c
```

```gdb
bt 4
p cs->exception_index
set $e = &((RISCVCPU *)cs)->env
p $e->priv
p/x $e->pc
p/x $e->medeleg
p/x ($e->medeleg & 0x100)
```

![QEMU 异常处理入口及 CPU 状态](figures/02_ecall_exception_before.png)

*图 4.5.3-3：宿主机断点命中时的异常编号、调用栈和委托配置。*

调用栈显示 `tcg_cpu_exec → cpu_exec → cpu_handle_exception → riscv_cpu_do_interrupt`。在 `target/riscv/cpu_helper.c:507` 处，`cs->exception_index=8`，`priv=0`，`pc=0x8000a2`，与客户机观察结果一致。此时 QEMU 已识别异常，但架构相关的异常进入处理尚未完成。

继续记录 `mstatus`、`stvec`、`sscratch` 和 `gpr[2]`，使用 `finish` 执行完整个异常处理函数，再读取相同状态以及 `scause`、`sepc`。

![异常处理完成后的寄存器状态](figures/03_ecall_exception_after.png)

*图 4.5.3-4：QEMU 模拟硬件完成异常进入。*

| 项目 | 处理前 | 处理后 |
| --- | --- | --- |
| priv | 0（U） | 1（S） |
| pc | `0x8000a2` | `0xffffffffc0200e70` |
| scause | 未记录 | `0x8` |
| sepc | 未记录 | `0x8000a2` |
| stvec | `0xffffffffc0200e70` | 不变 |
| mstatus | `0x8000000000046002` | `0x8000000000046020` |
| sscratch | `0xffffffffc04b1000` | 不变 |
| sp（gpr[2]） | `0x7fffff50` | 不变 |

`riscv_cpu_do_interrupt()` 根据异常原因、当前特权级及委托配置选择处理层级。对于本次委托到 S 态的同步异常，QEMU 保存原 PC 到 `sepc`，设置 `scause`，更新状态寄存器，选择 `stvec` 所指定的入口并切换特权级。上述为结合函数职责和实测结果整理的关键流程，并非逐行单步记录。

从 `mstatus` 的变化可以看出，SIE（bit 1）由 1 变为 0，SPIE（bit 5）由 0 变为 1，SPP（bit 8）为 0，记录异常来自用户态。值得注意的是，sp 和 sscratch 都没有改变。硬件已经进入 S 态，但还未完成栈切换，后续必须由 uCore 的汇编入口处理。

#### （4）uCore 切换内核栈并分配 TrapFrame

为了可靠地停在内核陷阱入口，重新调试时在 B 的 ecall 断点处提前执行：

```gdb
set riscv use-compressed-breakpoints off
thbreak *0xffffffffc0200e70
info breakpoints
```

C 捕获异常并执行 `finish` 后恢复 QEMU，B 命中 `__alltraps`。此时 PC 等于 stvec，sp 仍为用户栈地址。使用 `x/12i $pc` 查看汇编，随后执行三次 `si`，分别观察栈交换、条件跳转和空间分配：

```asm
csrrw sp,sscratch,sp
bnez  sp, ...
csrr  sp,sscratch       # 本次用户态陷阱跳过此指令
addi  sp,sp,-288
```

![内核栈切换和 TrapFrame 空间分配](figures/04_kernel_stack_switch.png)

*图 4.5.3-5：逐条执行 SAVE_ALL 开头的三条有效指令。*

| 阶段 | sp 实测值 |
| --- | --- |
| 进入 `__alltraps` | `0x7fffff50` |
| `csrrw` 执行后 | `0xffffffffc04b1000` |
| `bnez` 跳转后 | `0xffffffffc04b1000` |
| `addi` 执行后 | `0xffffffffc04b0ee0` |

交换指令将 sscratch 中的内核栈顶写入 sp，并把原用户 sp 放入 sscratch；由于新的 sp 非零，分支跳过内核态陷阱使用的恢复指令。实际分配大小经 GDB 验证如下：

```gdb
p/d (unsigned long)0xffffffffc04b1000 - (unsigned long)$sp
p/d sizeof(struct trapframe)
```

两项结果均为 288，即 32 个通用寄存器槽和 4 个 CSR 槽，每项占 8 字节。

#### （5）SAVE_ALL 保存现场并传递 TrapFrame

在 `addi` 之后保存 TrapFrame 指针，通过反汇编确定保存指令结束的位置，再设置临时硬件断点：

```gdb
set $tf = (struct trapframe *)$sp
thbreak *0xffffffffc0200eda
c
```

SAVE_ALL 后半部分先保存通用寄存器，再用 `csrrw s0,sscratch,zero` 取回原用户 sp 并清零 sscratch；通过 `csrr` 读取 sstatus、sepc、stval 和 scause，并保存到相应槽位。最后执行 `mv a0,sp`，把 TrapFrame 地址传给 `trap()`。在断点处查看结构体，再单步执行 `mv a0,sp`，停在 `jal trap` 前。

![完整 TrapFrame 与 trap 函数参数](figures/05_trapframe_save.png)

*图 4.5.3-6：结构体定义、保存的现场和函数调用参数。*

| 项目 | 实测值 |
| --- | --- |
| sizeof(struct trapframe) | 288 |
| $tf | `0xffffffffc04b0ee0` |
| gpr.sp | `0x7fffff50` |
| gpr.a0 | 18 |
| status | `0x8000000000046020` |
| epc | `0x8000a2` |
| tval | 0 |
| cause | 8 |
| 当前 PC | `0xffffffffc0200edc`（`jal trap`） |
| 当前 sp、a0 | `0xffffffffc04b0ee0` |

实际 a0 已经是 C 函数参数，而 `gpr.a0` 仍保存用户调用号。因此内核必须从 TrapFrame 中读取系统调用号，不能直接读取此时的硬件 a0。当前工程使用成员 `tval` 而非 `badvaddr`；通过 `ptype struct trapframe` 确认了结构体定义。

#### （6）系统调用分发及返回值写回

B 单步进入 `trap()` 后，查看 `exception_handler()` 源码，并在内核 `syscall()` 入口设置断点：

```gdb
list exception_handler
thbreak kern/syscall/syscall.c:syscall
c
p/x $tf
p/x current->tf
p/d current->pid
p/x $tf->epc
p/d $tf->gpr.a0
```

![用户态异常分支与内核 syscall 入口](figures/06a_syscall_dispatch.png)

*图 4.5.3-7：epc 修正及当前进程的 TrapFrame。*

实际 `current->tf` 与 `$tf` 均为 `0xffffffffc04b0ee0`，PID 为 2。进入 `syscall()` 时，epc 已从 `0x8000a2` 变为 `0x8000a6`，而 gpr.a0 仍为 18。这与 `trap.c` 中的 `tf->epc += 4` 一致：硬件保存的是异常指令地址，内核负责将系统调用的返回地址推进到下一条指令。

随后在内核 `sys_getpid()` 处设置断点，检查调用栈和返回值来源：

```gdb
thbreak kern/syscall/syscall.c:sys_getpid
c
bt 6
p/d current->pid
p/d $tf->gpr.a0
list
```

![sys_getpid 调用链及函数源码](figures/06b_syscall_callchain.png)

*图 4.5.3-8：从汇编陷阱入口到具体系统调用的调用栈。*

调用栈完整显示 `__alltraps → trap → trap_dispatch → exception_handler → syscall → sys_getpid`。`syscall()` 使用调用号 18 从函数指针表中选择 `sys_getpid()`，后者直接返回 `current->pid`。GDB 在函数内显示 PID 为 2，TrapFrame 中的 a0 此时仍是 18。

执行 `finish` 得到返回值 2，再停在现场恢复入口：

```gdb
finish
thbreak *0xffffffffc0200ee0
c
p/d $tf->gpr.a0
p/x $tf->epc
p/x $tf->gpr.sp
info registers pc sp
```

![系统调用返回值写回 TrapFrame](figures/07_syscall_result.png)

*图 4.5.3-9：RESTORE_ALL 执行前的待恢复现场。*

`__trapret` 处的 PC 为 `0xffffffffc0200ee0`，sp 仍指向 TrapFrame，`gpr.a0=2`、`epc=0x8000a6`、`gpr.sp=0x7fffff50`。可见返回值已经写入内存中的 TrapFrame，接下来才由 RESTORE_ALL 恢复实际寄存器。

#### （7）QEMU 处理 sret 与返回用户态

RESTORE_ALL 从 TrapFrame 恢复 sstatus、sepc 和通用寄存器，根据 SPP 为 0 的情况将内核栈顶重新写入 sscratch，最后恢复用户 sp。本次反汇编显示 `sret` 位于 `0xffffffffc0200f3c`。

为补充宿主机侧的观察，另一次运行停在 getpid 的 ecall 前，在 B 提前设置用户返回断点 `thbreak *0x8000a6`，C 附加 QEMU 后设置如下断点，并通过 `info breakpoints` 确认设置成功。先恢复 C，再继续 B，最终 C 命中 `target/riscv/op_helper.c:76`。

```gdb
tbreak helper_sret if env->sepc == 0x8000a6 && env->gpr[10] == 2
info breakpoints
c
```

在 C 中记录 sret 前后的模拟 CPU 状态：

```gdb
bt 4
set $e = env
p $e->priv
p/x $e->sepc
p/d $e->gpr[10]
p/x $e->gpr[2]
p/x $e->mstatus
p/x ($e->mstatus & 0x100)
p/x $e->sscratch
finish
p $e->priv
p/x $e->mstatus
p/x $e->sscratch
```

![QEMU helper_sret 执行前后的状态](figures/08_sret_privilege_switch.png)

*图 4.5.3-10：sret 模拟执行和特权级恢复。*

| 项目 | 执行前 | 执行后 |
| --- | --- | --- |
| priv | 1（S） | 0（U） |
| sepc | `0x8000a6` | 未再次读取 |
| a0 | 2 | 客户机返回断点确认仍为 2 |
| sp | `0x7fffff50` | 客户机返回断点确认不变 |
| mstatus | `0x8000000000046020` | `0x8000000000046002` |
| SPP（bit 8） | 0 | 0（由 mstatus 得出） |
| sscratch | `0xffffffffc04b1000` | 不变 |

`helper_sret()` 的主要职责是检查执行权限，取得 sepc 指定的返回地址，根据 SPP 恢复特权级，并更新中断使能相关状态。此次 `finish` 的返回值为 8388774，即 `0x8000a6`，随后生成的宿主代码继续使用该目标地址。上表中的状态变化按实际 QEMU 4.1.1 输出记录，不将其推广为所有版本的 CSR 实现细节。

C 执行 `c` 后，B 命中用户返回断点，检查 PC、sp 和 a0，并与之前保存的现场比较：

```gdb
info registers pc sp a0
x/i $pc
p $pc == $user_pc + 4
p $sp == $user_sp
```

![系统调用返回后的用户寄存器](figures/09_user_return.png)

*图 4.5.3-11：返回地址、用户栈和系统调用结果的最终验证。*

PC 为 `0x8000a6`，当前指令为 `sd a0,28(sp)`，sp 为 `0x7fffff50`，a0 为 2。两个比较表达式均返回 1。至此，getpid 的调用号传递、硬件异常进入、软件现场保存、系统调用分发、现场恢复及特权级返回都获得了对应的调试证据。

#### （8）TCG 指令翻译及与 Lab2 的联系

QEMU 在 x86-64 宿主机上运行 RISC-V 客体代码时，不能直接执行客体机器指令。TCG（Tiny Code Generator）将客体指令译成中间操作，再生成宿主机器代码，通常以 Translation Block（TB）为单位执行和缓存。对于涉及异常或特权级切换的指令，生成的代码可以调用 QEMU 的 C helper 完成复杂的 CPU 状态更新。

本次 ecall 的宿主调用栈显示异常由 `cpu_exec()` 进入 `cpu_handle_exception()`，再由 RISC-V 的异常处理函数更新架构状态；sret 的调用栈则直接显示 `cpu_loop_exec_tb → cpu_tb_exec → code_gen_buffer → helper_sret`。其中 `code_gen_buffer` 是动态生成代码所在的区域。这说明 helper 不是由 uCore 直接调用，而是由 QEMU 的执行机制调用。此次观察的是异常处理与已生成代码的执行，没有单独在翻译器内部设置断点，也没有采集 TCG 中间操作日志。

Lab2 的双重 GDB 调试同样运行在 QEMU 的模拟执行框架上，但主要关注客体虚拟地址如何经 MMU/TLB 和页表转换为物理地址。TCG 指令翻译与 MMU 地址翻译不是同一件事：前者处理指令的执行形式，后者处理访存地址与权限。Lab5 中 ecall 前的用户指令、内核入口取指和 TrapFrame 读写仍需要地址转换，而异常进入与返回又改变了模拟 CPU 的权限状态。两次实验从不同角度观察了 QEMU 如何用软件实现 RISC-V 硬件行为。

#### （9）调试中遇到的问题及 AI 辅助排查

调试过程中遇到的主要问题及解决方法如下。

| 问题 | 排查与处理 |
| --- | --- |
| 宿主 GDB 找不到 QEMU 内部函数 | 向 AI 提供 `info functions` 的空输出后，按建议使用 `file` 和 `readelf -S` 检查，确认安装目录中的 QEMU 为 stripped 版本；通过 `find` 找到 `build-debug` 下保留调试信息的编译产物。随后通过 `make debug QEMU=...` 指定该版本，无须重新编译。 |
| 用户态无法设置内核入口断点 | `thbreak *0xffffffffc0200e70` 报 Cannot access memory。根据排查建议关闭 GDB 对压缩断点长度的自动判断（`set riscv use-compressed-breakpoints off`），再次设置临时硬件断点成功。这是针对当前 GDB 环境的处理，不改变客体指令集。 |
| 恢复 QEMU 后错过陷阱入口 | 初次按 AI 建议删除断点并依赖 Ctrl+C 异步暂停，结果 hello 直接运行结束。重新安排顺序：在执行 ecall 之前预设客体内核入口断点，宿主异常处理完成后由该断点接管。 |
| 宿主 sret 断点未生效 | 中途尝试暂停宿主 GDB 设置断点时，没有获得正常的断点创建提示，客户机已经返回。解决方法是在客体 ecall 暂停时附加宿主 GDB，提前设置并检查 sret 条件断点，再恢复执行。 |
| GDB 表达式与字段名称错误 | 栈指针直接参与减法出现类型错误，使用 `unsigned long` 显式转换后得到 288；访问 `badvaddr` 失败后，使用 `ptype` 确认实际字段是 `tval`。 |

AI 主要用于解释寄存器和调用栈、设计断点、排查调试环境以及调整操作顺序。部分初始建议并不适用，最终以终端输出为准。例如在断点未确认设置成功时继续运行会丢失现场，不能仅凭出现 `(gdb)` 或输入过命令就认为断点有效。实验中通过 `info breakpoints`、实际命中提示及前后寄存器比较完成验证。本节记录了本次实际交互中的主要排查过程；其他实验提示词统一见 `report/prompt.md`。

---

# 五、关键知识理解

## 5.1 用户态与内核态

Lab4 创建的内核线程可以直接调用内核函数，而 Lab5 中的用户程序不能这样做。RISC-V 的 U Mode 与 S Mode 提供了不同的执行权限，页表中的 `PTE_U` 等标志则限制用户程序能够访问的内存。两者共同构成用户程序与内核之间的隔离：即使用户知道某个内核函数地址，也不能因此获得执行该函数所需的权限。

需要区分特权级切换与进程切换。执行 `ecall` 时，CPU 从用户态陷入内核态，当前进程通常仍然是原来的 `current`；只有需要等待资源、主动让出 CPU 或被调度器抢占时，才可能切换到另一个进程。系统调用返回也不必然伴随进程切换。

用户进程具有用户栈和内核栈。用户栈保存用户函数的执行信息，内核栈用于处理 Trap 和执行内核函数。内核不能无条件相信用户提供的栈指针，因此 `SAVE_ALL` 需要先取得可信的内核栈，再保存用户现场。这就是 Lab5 相比 Lab4 增加栈切换逻辑的原因。

## 5.2 系统调用

系统调用不是普通函数调用。用户程序调用 `getpid()` 等库函数时，用户库按照本实验约定将系统调用号放入 `a0`、参数放入 `a1~a5`，再执行 `ecall`。CPU 通过 Trap 机制进入内核，由 `exception_handler()` 识别 `CAUSE_USER_ECALL`，之后才进入 `syscall()`。

内核采用系统调用表而不是为每种调用建立独立的异常入口。`syscall()` 读取 TrapFrame 中保存的调用号和参数，检查编号有效性，再调用相应的 `sys_xxx()`。包装函数负责参数转换和必要的地址检查，真正的进程管理工作由 `do_fork()`、`do_wait()` 等函数完成。

这里有两个容易混淆的细节：第一，系统调用号与返回值共用 `a0`，内核通过修改保存的 `tf->gpr.a0` 将结果交给用户程序；第二，`ecall` 的返回地址需要主动增加 4，而能够恢复的缺页异常应保留原指令地址。这是因为前者已经完成了请求处理，后者需要重新执行尚未成功的访存指令。

用户指针的检查也属于系统调用设计的重要部分。例如 `wait` 的退出码地址不仅需要位于允许访问的用户地址范围，还需要具备写权限，并考虑 COW。否则用户可以通过向内核传入非法地址，绕过正常的用户态访问限制。

## 5.3 TrapFrame 与用户态返回

TrapFrame 与 Lab4 中的 `context` 都用于保存执行信息，但用途不同。`context` 保存内核线程切换时需要恢复的寄存器，使 `switch_to()` 能够从之前的内核执行位置继续运行；TrapFrame 则保存 Trap 前的通用寄存器和相关 CSR，使内核能够恢复被打断的执行现场。

| 字段或寄存器 | 在本实验中的作用 |
| --- | --- |
| `sepc` / `tf->epc` | 保存 Trap 对应的指令地址以及之后的返回地址 |
| `scause` / `tf->cause` | 区分系统调用、缺页和其他异常或中断 |
| `stval` / `tf->tval` | 保存与异常有关的信息，例如缺页虚拟地址 |
| `sstatus.SPP` | 记录陷入前的特权级，决定 `sret` 返回 U Mode 还是 S Mode |
| `sstatus.SPIE` | 保存陷入前的 SIE 状态，供异常返回恢复 |
| `sstatus.SIE` | 控制 S Mode 的全局中断使能 |
| `sscratch` | 本实验用于辅助区分 Trap 来源并取得内核栈 |

在本实验的约定中，用户态运行时 `sscratch` 保存内核栈顶，内核态运行时将其置零。来自用户态的 Trap 通过 `SAVE_ALL` 切换栈并保存原用户 `sp`；来自内核态的 Trap 则继续使用内核栈。`RESTORE_ALL` 根据保存的 SPP 决定是否重新设置 `sscratch`，再恢复寄存器和栈指针。

首次进入用户态时并没有真实的用户 Trap 可以恢复。因此 `load_icode()` 构造一个初始 TrapFrame，把 `epc` 设置为 ELF 入口、`sp` 设置为用户栈顶，清除 SPP 和 SIE，并设置 SPIE。之后复用已有 `forkrets()` 和 `__trapret`，让 `sret` 完成特权级切换。这与普通系统调用返回共用同一条底层路径，只是 TrapFrame 的来源不同。

## 5.4 用户进程地址空间

一个用户进程的地址空间不是一块连续的物理内存。进程看到的是虚拟地址，各虚拟页通过页表映射到物理页。Lab5 中几个结构的关系如下：

```text
proc_struct
    ├── mm ──> mm_struct
    │             ├── VMA 链表：合法地址区间与逻辑权限
    │             └── pgdir：页表根地址
    └── pgdir：切换地址空间时使用的页表物理地址
                         ↓
                      PTE → Page 对应的物理页
```

VMA 和页表描述的是不同层次的信息。VMA 表示某段地址是否属于进程以及允许进行哪些操作；PTE 表示该虚拟页是否已经建立映射，以及硬件当前允许的访问方式。例如一段用户栈可以已经建立 VMA，但其中并非每一页都已经分配物理内存。COW 页面则可以在 VMA 中允许写入，却暂时在 PTE 中清除写权限。

`mm_count` 记录地址空间被多少执行实体引用，物理页的 `page_ref()` 则记录页面引用情况。两者不能混为一谈：普通 fork 的父子进程可以拥有不同的 `mm_struct`，同时通过 COW 引用同一个物理页；`CLONE_VM` 则直接共享整个地址空间。

切换进程时需要使用正确的页表根地址更新 `satp`。修改映射或权限之后还要处理 TLB，否则 CPU 可能继续使用旧的地址转换结果。例如建立 COW 时只清除内存中的 `PTE_W` 而不刷新相应 TLB，就可能使父进程仍然按旧权限写入共享页。

## 5.5 ELF 程序加载

ELF 文件描述了程序如何被装入内存，并不等于已经建立好的用户地址空间。对于程序加载，主要关注 ELF Header 中的入口和 Program Header 表，而不是简单地将整个 ELF 文件复制到一块连续内存中执行。

`load_icode()` 遍历可加载段，依据 `p_va` 决定目标虚拟地址，依据 `p_offset` 和 `p_filesz` 确定从文件复制的数据，再按照 `p_memsz` 确定实际内存范围。若 `p_memsz > p_filesz`，多出的区域需要清零。例如未初始化的全局变量通常位于 BSS 中，文件不必保存大量零字节，但程序运行时必须获得符合要求的初始值。

段的起始地址可能不是页对齐的，因此装载过程要按页分配内存，并计算每页与实际文件数据区间的交集。不同段的读、写、执行权限也需要转换为 VMA 和 PTE 权限，而不是把所有用户页面都设置成可读写执行。

加载完成后，内核还需建立用户栈、设置入口地址和用户态 TrapFrame。只有这几部分都准备好，程序才能通过异常返回路径开始执行。Lab5 的预加载仅改变 ELF 数据来源，并不省略上述装载步骤。

## 5.6 fork

`fork()` 的特点是一次调用产生两个执行流。父进程获得子进程 PID，子进程获得 0。它们从同一个系统调用之后的位置继续运行，但此后可以由调度器分别调度。

实现这一语义的关键不是让子进程再次执行 `fork()`，而是复制父进程的 TrapFrame。`copy_thread()` 为子进程建立内核栈上的现场，将其 `a0` 修改为 0，并保留已经推进的 `epc`；父进程的系统调用返回值由 `syscall()` 写入。子进程第一次被调度时通过已有返回路径恢复现场。

`do_fork()` 还必须维护 PID 哈希表、全局进程链表和父子兄弟关系。这些关系不仅用于记录进程身份，也决定后续 `wait` 能否正确找到子进程、`exit` 能否把孤儿交给 init。PCB、内核栈和地址空间都准备完成后才将子进程置为可运行状态，能够避免调度到尚未初始化完成的进程。

普通 fork 要求父子进程拥有独立的用户内存视图，但不要求一开始就使用不同的物理页。本实验通过 COW 实现这一点，而 `CLONE_VM` 的语义不同，它允许共享地址空间并直接观察对方的修改。

## 5.7 exec

`fork` 和 `exec` 分别解决创建进程与替换程序的问题。`fork` 增加一个新的进程执行实体；`exec` 保留当前进程的身份，替换其用户地址空间和执行内容。常见的使用方式是先 fork，再由子进程 exec 新程序。本实验启动第一个用户程序时，先创建运行 `user_main()` 的内核线程，再通过 exec 将其转变为用户程序的执行环境。

替换地址空间时，需要注意旧页表仍然可能被 CPU 使用，程序名和 ELF 数据也可能来自旧用户地址空间。因此本实验先保存后续需要的数据，再切换到内核页表，解除对旧 `mm` 的引用，最后建立新的程序映像。若旧空间已经释放而新程序装载失败，就不能简单返回原用户程序继续执行。

exec 成功后，原来的用户函数调用链已经失效。新的 TrapFrame 决定接下来从 ELF 入口开始运行，而不是从原用户程序的 exec 调用之后继续执行。这也解释了为什么 `kernel_execve()` 成功时使用 `forkrets()` 而不是普通 C 函数返回。

## 5.8 exit 与 wait

进程退出不等于立即释放全部资源。`do_exit()` 可以在切换到内核页表后解除用户地址空间引用，但此时还在使用当前进程的内核栈，不能直接释放它。退出码及 PCB 也需要保留，以便父进程获取结束状态。因此退出进程进入 `PROC_ZOMBIE`，再调用调度器离开 CPU。

`do_wait()` 根据 PID 查找子进程。找到僵尸进程时，先取得退出码，必要时通过 `copy_to_user()` 写回，再移除进程链表和哈希表记录，释放内核栈与 PCB；若子进程仍存活，则设置 `PROC_SLEEPING` 和 `WT_CHILD` 后调度，等待被子进程退出事件唤醒。唤醒后重新检查，而不是直接假设目标已经退出。

父进程提前退出时，子进程由 initproc 接管。这样即使原父进程不再存在，子进程退出后仍有回收者，避免长期留下僵尸进程。

`yield` 和 `kill` 也涉及状态与调度，但与 exit 不同。`yield` 只提出重新调度请求，进程仍可继续运行；`kill` 设置 `PF_EXITING` 并在必要时唤醒目标，让目标在适当的内核处理路径完成退出，而不是由调用者直接释放正在使用的目标资源。时钟中断设置 `need_resched` 则使不主动让出 CPU 的用户程序也能被抢占。

## 5.9 Copy on Write

如果 fork 时立即复制父进程所有用户物理页，创建成本会随地址空间中已映射的数据量增长。若子进程随后 exec 或只读取数据，这些复制可能没有必要。COW 利用页表保护将复制推迟到第一次写入。

建立 COW 映射时，父子各有自己的页表，但原本可写的私有页暂时共享同一物理页。两边清除 `PTE_W`、设置 `PTE_COW` 并维护引用计数。当某一方写入时，硬件产生 Store Page Fault，内核检查 VMA 的逻辑权限以及 COW 标记。如果还有其他引用，就分配新页并复制数据；如果当前映射已经独占物理页，则可以直接恢复写权限，省去复制。

需要区分普通只读页面与 COW 页面。前者本来就不允许写，不能仅因为发生写缺页就赋予写权限；后者逻辑上允许写，只是为延迟复制而暂时撤销硬件写权限。对于可恢复的 COW 缺页，处理完成后保持原 `epc`，让用户指令重新执行。

内核直接通过物理页对应的内核地址写数据时，可能不经过用户 PTE 的硬件写保护。因此 `copy_to_user()` 必须显式检查权限并处理 COW，否则 `do_wait()` 写退出码之类的正常操作也可能改变其他进程共享的页面。跨页写入还需要考虑后一页检查或分配失败的问题，本实验先完成目标页准备再复制数据，专项测试验证了失败时目标字节保持原值。

Dirty COW 案例进一步说明，权限判断、引用计数和实际写入之间必须保持一致。单核实验中的关中断临界区能够防止相关操作被本机中断打断，但不能据此认为已经验证了 Linux 多核环境下的全部并发安全问题。本实验实际验证的是 uCore 的页面隔离、写入权限和失败处理。

---

# 六、测试与验证

## 6.1 编译验证

最终本地验收在 `code/` 下执行：

```bash
make clean
make -j4
```

交叉编译器版本为 SiFive GCC-Metal 10.2.0。终端关键输出如下（节选）：

```text
rm -f -r obj bin
+ cc kern/trap/trap.c
+ cc kern/trap/trapentry.S
+ cc kern/mm/pmm.c
+ cc kern/mm/vmm.c
+ cc kern/process/proc.c
+ cc kern/syscall/syscall.c
+ ld bin/kernel
riscv64-unknown-elf-objcopy bin/kernel --strip-all -O binary bin/ucore.img
```

内核和用户程序均成功编译，最终生成 `bin/kernel` 和 `bin/ucore.img`。集成代码补充了 `print_pgdir()` 的 Sv39 页表遍历实现。编译中仍有两处警告：`kmalloc.c:92` 的整数到指针类型转换，以及 `testbss.c:29` 中测试非法访问的数组越界操作。两处警告均未阻止构建完成。

---

## 6.2 QEMU 运行验证

小组集成阶段使用 QEMU 4.1.1 运行默认的 hello 程序。启动和运行输出节选如下：

```text
memory management: default_pmm_manager
check_alloc_page() succeeded!
check_pgdir() succeeded!
check_boot_pgdir() succeeded!
use SLOB allocator
kmalloc_init() succeeded!
check_vma_struct() succeeded!
check_vmm() succeeded.
++ setup timer interrupts
kernel_execve: pid = 2, name = "hello".
Hello world!!.
I am process 2.
hello pass.
all user-mode processes have quit.
init check memory pass.
```

内存管理自检通过后，`kernel_execve()` 加载 PID 为 2 的 hello 程序。程序输出自身 PID 并正常结束，init 回收用户进程后完成内存检查。随后系统进入内核监视器。上述输出来自小组集成运行，与最终本地官方评分属于不同测试记录。

---

## 6.3 官方测试

最终验收采用 SiFive RISC-V GCC 10.2.0，在保留原版测试程序的情况下执行：

```bash
make clean
make -j4
make grade
```

| 测试用例 | Result | Output |
| --- | :---: | :---: |
| `badsegment` | OK | OK |
| `divzero` | OK | OK |
| `softint` | OK | OK |
| `faultread` | OK | OK |
| `faultreadkernel` | OK | OK |
| `hello` | OK | OK |
| `testbss` | OK | OK |
| `pgdir` | OK | OK |
| `yield` | OK | OK |
| `badarg` | OK | OK |
| `exit` | OK | OK |
| `spin` | OK | OK |
| `forktest` | OK | OK |

```text
Total Score: 130/130
```

13 个测试用例的结果与输出检查全部通过。

上述评分为已记录的 GCC 10.2.0 本地官方测试结果；最新整合版本重新构建成功，若再次执行官方评分，应以对应终端输出为准。

---

## 6.4 拓展任务验证

| 拓展任务 | 验证方式与结果 |
| --- | --- |
| 用户程序预加载 | 结合 Makefile、`KERNEL_EXECVE` 和 `load_icode()` 分析构建阶段与运行阶段，见 4.5.1 |
| Copy on Write / Dirty COW | 小组专项测试通过，实际输出及页面状态见 4.3.6、4.5.2；Dirty COW 为原理分析 |
| GDB 系统调用调试 | 三终端双重 GDB 验证 getpid 的异常进入、TrapFrame、系统调用分发与 sret 返回，见 4.5.3（11 张实测截图） |

`waitkill` 和 `forktree` 的运行结果分别记录于 4.4.6 和 4.3.6。

---

# 七、实验结果

四个功能模块整合后，已记录的本地官方评分为 **130/130**，最新整合版本重新构建成功。小组集成阶段的 QEMU 运行、Function 3 专项测试和 GDB 调试结果如下。

| 内容 | 结果 |
| --- | --- |
| 用户程序加载与执行 | `hello pass.`，内存检查通过 |
| 系统调用 | 双重 GDB 跟踪 `getpid()`，验证 U → S → U、现场恢复及返回 PID 2 |
| 进程复制及 COW | 专项测试全部通过 |
| 退出、等待、让出和终止 | 官方相关用例通过 |
| waitkill / forktree | 终止与多层进程回收检查通过 |
| 官方评分 | 130/130（SiFive GCC 10.2.0） |

双重 GDB 的 11 张实测截图、关键寄存器和问题排查记录见 4.5.3。

---

# 八、实验总结

本次实验在 Lab4 的进程管理基础上加入了用户程序加载、系统调用和用户进程管理。通过 `load_icode()` 建立用户地址空间并构造 TrapFrame，再利用异常返回机制进入用户态；用户程序需要内核服务时，则通过 `ecall` 进入系统调用处理流程。

实验中比较重要的是理解几个模块之间的联系。`fork()` 不仅需要创建 PCB，还要处理地址空间和子进程执行现场；`exit()` 与 `wait()` 配合完成资源回收，不能在进程仍使用内核栈时直接释放它。COW 拓展则将物理页复制推迟到写入时，同时要求正确维护页表权限和引用计数，内核写用户内存时也需要遵守这一规则。

双重 GDB 调试中，QEMU 完成异常进入后 sp 仍指向用户栈，直到 SAVE_ALL 执行才切换到内核栈。随后在系统调用分发和恢复入口分别观察到了 epc 加 4、a0 写回以及用户栈的恢复。这样可以区分硬件异常机制与内核软件处理各自承担的工作。调试过程中也确认了提前设置断点和检查调试符号的重要性。最终已记录的本地官方评分为 130/130，小组 COW 专项测试全部通过。
