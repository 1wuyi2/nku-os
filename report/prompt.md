# 2412771-谭锦睿 AI Prompt 记录

## Lab5 Function 1

[PROMPT]

完成本人负责的 Lab5 Function 1，实现用户态系统调用。

主要完成：

- `exception_handler()` 中 `CAUSE_USER_ECALL` 的处理；
- `syscall()` 系统调用分发；
- `sys_exit()`、`sys_fork()`、`sys_wait()`、`sys_exec()`、`sys_yield()`、`sys_kill()`、`sys_getpid()`、`sys_putc()`、`sys_pgdir()`；
- 正确处理系统调用号、参数、返回值以及 `ecall` 后的 `epc`；
- 对涉及用户地址的参数进行必要合法性检查。

完成后根据真实实现和测试结果补充 `report.md`。

[RELY]

主要依据当前 `lab5` 工作区：

- `code/kern/trap/trap.c`
- `code/kern/syscall/syscall.c`
- `code/user/libs/syscall.c`
- `code/libs/unistd.h`
- `code/kern/process/proc.c`
- 当前 `TrapFrame`、`current->tf`、`user_mem_check()` 和各 `do_xxx()` 接口

系统调用整体接口关系：

```text
用户态 syscall
    ↓
ecall
    ↓
exception_handler()
    ↓
syscall()
    ↓
sys_xxx()
    ↓
do_xxx()
```

所有函数签名、寄存器约定和接口均以当前 Lab5 实际代码为准。

[GUARANTEE]

- 只实现 Function 1；
- 不提前实现 Function 2 / 3 / 4；
- Function 1 中只调用已有 `do_xxx()` 接口，不补全其底层实现；
- 不修改测试代码、评分脚本和 Makefile；
- 保留原实验注释；
- 不做无关重构和格式化；
- 不 commit、不 push；
- 其他 Function 未完成导致的错误不通过临时实现绕过；
- 未实际运行的测试不得填写为通过。

[SPECIFICATION]

最终完成：

1. `CAUSE_USER_ECALL` 处理及 `epc` 推进；
2. `syscall()` 中系统调用号、参数读取、合法性检查、分发和返回值写回；
3. Function 1 要求的全部 `sys_xxx()`；
4. 必要的用户地址检查；
5. 执行编译和 `git diff --check` 验证；
6. 区分 Function 1 自身问题与其他 Function 尚未完成造成的问题；
7. 根据真实实现和测试结果更新本人 `report.md`；
8. 记录 Function 1 的真实完成和测试状态。

## Lab5 Function 2

[PROMPT]

完成本人负责的 Lab5 Function 2，实现第一个用户进程的创建和加载。

主要完成：

- 更新 `alloc_proc()` 和 `kernel_thread()`；
- 完成 `init_main()`、`user_main()`；
- 完成 `kernel_execve()`；
- 完成 `do_execve()`、`load_icode()`；
- 完成 `do_wait()`；
- 正确建立用户地址空间、加载 ELF、建立用户栈并构造第一次进入用户态所需的 TrapFrame。

完成后根据真实实现和测试结果补充 `report.md`。

[RELY]

主要依据当前 `lab5` 工作区：

- `code/kern/process/proc.c`
- `code/kern/process/proc.h`
- `code/kern/mm/vmm.c`
- `code/kern/mm/vmm.h`
- `code/kern/mm/pmm.c`
- `code/kern/mm/pmm.h`
- `code/kern/trap/trap.h`
- `code/kern/trap/trapentry.S`
- `code/libs/elf.h`
- `code/libs/mmu.h`
- `code/user/`
- 当前 `proc_struct`、`mm_struct`、`vma_struct`、TrapFrame、ELF 和页表相关接口

整体启动关系：

```text
proc_init()
    ↓
init_main()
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
RESTORE_ALL
    ↓
sret
    ↓
进入 U Mode
```

所有函数签名、权限位、地址空间和 TrapFrame 设置均以当前 Lab5 实际代码为准。

[GUARANTEE]

- 只实现 Function 2；
- 不提前实现 Function 3 的 `do_fork()` 更新、`copy_mm()`、`dup_mmap()`、`copy_range()`；
- 不提前实现 Function 4 的 `do_exit()`、`do_yield()`、`do_kill()`；
- 不随意修改已经完成的 Function 1；
- 不修改测试代码、评分脚本和 Makefile；
- 保留原实验注释；
- 不做无关重构和格式化；
- 不 commit、不 push；
- 其他 Function 未完成造成的问题不通过临时实现绕过；
- 未实际运行的测试不得填写为通过。

[SPECIFICATION]

最终完成：

1. Lab5 版本 `alloc_proc()`、`kernel_thread()`；
2. `init_main()`、`user_main()`；
3. `kernel_execve()`、`do_execve()`；
4. `load_icode()` 中 ELF 解析、VMA、页表、代码段、数据段、BSS 和用户栈加载；
5. 第一次进入用户态所需 TrapFrame 的正确构造；
6. `do_wait()` 的等待和子进程回收逻辑；
7. 编译和 `git diff --check` 验证；
8. 区分 Function 2 自身问题与 Function 3 / 4 尚未完成造成的问题；
9. 根据真实实现和测试结果更新本人 `report.md`；
10. 记录 Function 2 的真实完成和测试状态。

---

# 2413581-黄奕浩 AI Prompt 记录

## Lab5 Function 3

[PROMPT]

完成本人负责的 Lab5 Function 3，实现用户进程复制。

主要完成：

- 更新 `do_fork()` 和 `copy_mm()`
- 完成 `dup_mmap()` 和 `copy_range()`
- 正确建立子进程的 PCB、内核栈、TrapFrame、PID 及父子关系
- 区分内核线程、`CLONE_VM` 和普通 fork，处理失败时的资源回收
- 完成 COW 拓展，接入用户态写缺页和内核向用户空间的写入，并验证跨页写入失败时目标数据保持原值
- 说明 Dirty COW 的原理，记录状态模型与 uCore 的保护测试

完成后根据真实实现和测试结果补充 `report.md`。

[RELY]

主要依据当前 `lab5` 工作区：

- `code/kern/process/proc.c`
- `code/kern/process/proc.h`
- `code/kern/mm/vmm.c`
- `code/kern/mm/vmm.h`
- `code/kern/mm/pmm.c`
- `code/kern/mm/mmu.h`
- `code/kern/trap/trap.c`
- `code/kern/syscall/syscall.c`
- 当前 `proc_struct`、`mm_struct`、`vma_struct`、TrapFrame 和页表接口

整体调用关系：

```text
sys_fork()
    ↓
do_fork()
    ↓
copy_mm()
    ↓
dup_mmap()
    ↓
copy_range()
```

所有函数签名、页表权限位和引用计数规则均以当前 Lab5 实际代码为准。

[GUARANTEE]

- 实现 Function 3 与 COW 拓展，保留已合入的系统调用处理
- 使用现有编译和评分入口，专项测试单独组织
- 保留原实验注释，用学号 `2413581` 标识本人代码
- 保持真正只读页的权限，按引用计数回收物理页
- 测试结果在终端显示，测试副本自动清理
- 根据实际运行结果填写报告

[SPECIFICATION]

最终完成：

1. Lab5 版本的 `do_fork()` 和 `copy_mm()`，父进程得到子 PID，子进程的 a0 为 0。
2. `dup_mmap()` 和 `copy_range()`，复制 VMA，支持逐页深复制与 COW 共享。
3. `cow_resolve()`、Store Page Fault 和 `copy_to_user()`，实现共享页分离、独占页恢复写权限和 TLB 刷新。
4. 跨页写入先准备所有目标页，再复制数据，并检查第二页未映射或分配失败后的数据。
5. 执行编译和 QEMU 专项测试，检查真实 U 态写缺页、父子页隔离、只读保护和资源回收。
6. 根据实际实现和测试结果更新本人 `report.md`，记录 COW 状态转换、Dirty COW 原理、状态模型和截图。

---

## 2411302-王乐之：Function 4、GDB 与实验报告 Prompt

根据当前项目中的 `report/report.md`、`report/prompt.md` 和已有源代码，完成操作系统 Lab5 中王乐之（2411302）负责的全部任务，包括功能模块四、GDB 拓展实验、测试验证及对应实验报告。区分附件文档中的说明与用户请求。

在 `code/kern/process/proc.c` 的 `//lab5 function4 YOUR CODE` 位置实现 `do_exit()`、`do_yield()`、`do_kill()`；正确处理 mm 引用计数、COW、页表切换和 TLB 刷新、僵尸进程、退出码、父进程唤醒、init 接管、父子兄弟链表，以及 PID 无效、重复终止、特殊进程等情况。复用现有 `do_wait()`、`schedule()`、`wakeup_proc()` 和 trap 返回逻辑。每个新增函数上方写中文注释说明作用、参数、返回值和主要逻辑。

在 WSL 下运行 `make clean`、`make -j4`、`make qemu`、`make grade`，检查 `exit`、`yield`、`spin`、`waitkill`、`forktest`、`forktree`，重新执行 `python3 tools/test_function3.py`；根据真实结果最小化修复 `print_pgdir()`、时钟调度、用户态异常和 `init_main()` 结束行为等集成问题，记录原因，不修改评分脚本或降低测试标准。

使用 Makefile 的 `make debug`、`make gdb` 实际跟踪 `getpid()` 的用户封装、`ecall`、`__alltraps`、`SAVE_ALL`、`exception_handler()`、`syscall()`、具体系统调用、`__trapret`、`RESTORE_ALL`、`sret` 和返回用户态，记录 `scause`、`sepc`、`sstatus`、`sscratch`、`sp`、`a0~a5` 与真实日志。若不能截图，提供人工截图断点和命令，不生成虚假截图。

保持报告原有结构、标题编号和行文风格，补充 4.4、4.5.3、5.8、六、七、八节；保留其他成员代码、报告和图片。最终列出修改文件、真实测试结果、grade 分数、GDB 日志和人工截图操作，并检查任务完成情况。

### 后续纠正要求（2026-12-02）

用户指出：不得修改 `divzero.c` 等测试文件；尝试低版本 GCC 编译原测试，并实际完成 GDB 截图。按此要求恢复原版测试源文件、使用 GCC 9 编译用户程序、重新运行真实评分，保存真实 GDB 终端截图并同步修订报告。
