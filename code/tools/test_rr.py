#!/usr/bin/env python3
"""Isolated correctness, preemption, fairness, and performance tests for Lab6 RR."""

import argparse
import csv
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]
TEST_C = Path(__file__).with_name("test_rr.c")
SLICES = (1, 5, 10)
TRIALS = 3
QEMU_TIMEOUT = 25
BUILD_TIMEOUT = 90


def result(name, status, detail=""):
    suffix = f" - {detail}" if detail else ""
    print(f"[Lab6 RR host] {name} {status}{suffix}")


def replace_once(path, old, new):
    text = path.read_text(encoding="utf-8")
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"injection anchor count for {path}: {count}: {old!r}")
    path.write_text(text.replace(old, new, 1), encoding="utf-8")


def add_test_dirs(makefile):
    text = makefile.read_text(encoding="utf-8")
    anchor = "KCFLAGS\t\t+= $(addprefix -I,$(KINCLUDE))"
    if text.count(anchor) != 1:
        raise RuntimeError("cannot find unique KCFLAGS anchor in Makefile")
    addition = ("KINCLUDE\t+= kern/rr_test\n"
                "KSRCDIR\t\t+= kern/rr_test\n\n")
    text = text.replace(anchor, addition + anchor, 1)
    makefile.write_text(text, encoding="utf-8")


USER_PROGRAM = r'''#include <defs.h>
#include <stdio.h>
#include <ulib.h>

#define RR_CHILDREN 3
#define RR_ITERATIONS 300000000UL

static volatile unsigned long rr_sink;

static void
cpu_work(int slot)
{
    unsigned long value = (unsigned long)(slot + 1);
    for (unsigned long i = 0; i < RR_ITERATIONS; i++)
    {
        value = value * 1664525UL + 1013904223UL + i;
    }
    rr_sink = value;
}

int
main(void)
{
    int pids[RR_CHILDREN];
    int start = (int)gettime_msec() + 200;
    cprintf("RRBENCH parent pid=%d children=%d iterations=%u start_ms=%d\n",
            getpid(), RR_CHILDREN, (unsigned int)RR_ITERATIONS, start);
    for (int i = 0; i < RR_CHILDREN; i++)
    {
        int pid = fork();
        assert(pid >= 0);
        if (pid == 0)
        {
            while ((int)gettime_msec() < start)
            {
            }
            cprintf("RRBENCH child_start slot=%d pid=%d ms=%u\n",
                    i, getpid(), gettime_msec());
            cpu_work(i);
            cprintf("RRBENCH child_done slot=%d pid=%d ms=%u checksum=%u\n",
                    i, getpid(), gettime_msec(), (unsigned int)rr_sink);
            return 10 + i;
        }
        pids[i] = pid;
    }
    yield();
    bool ok = 1;
    for (int i = 0; i < RR_CHILDREN; i++)
    {
        int status = -1;
        if (waitpid(pids[i], &status) != 0 || status != 10 + i)
        {
            ok = 0;
        }
    }
    cprintf("[Lab6 RR] process lifecycle %s\n", ok ? "PASS" : "FAIL");
    cprintf("RRBENCH DONE ms=%u\n", gettime_msec());
    return ok ? 0 : -1;
}
'''


def prepare_tree(dst, time_slice):
    shutil.copytree(
        ROOT,
        dst,
        ignore=shutil.ignore_patterns("bin", "obj", ".git", "*.log", "rr_results.csv"),
    )
    testdir = dst / "kern" / "rr_test"
    testdir.mkdir(parents=True)
    shutil.copy2(TEST_C, testdir / "test_rr.c")
    add_test_dirs(dst / "Makefile")
    (dst / "user" / "rrbench.c").write_text(USER_PROGRAM, encoding="utf-8")

    sched_h = dst / "kern" / "schedule" / "sched.h"
    replace_once(sched_h, "#define MAX_TIME_SLICE 5",
                 f"#define MAX_TIME_SLICE {time_slice}")

    sched_c = dst / "kern" / "schedule" / "sched.c"
    replace_once(sched_c, "#include <default_sched.h>",
                 "#include <default_sched.h>\n\nvoid test_rr_interfaces(void);")
    replace_once(sched_c, '    cprintf("sched class: %s\\n", sched_class->name);',
                 '    cprintf("sched class: %s\\n", sched_class->name);\n'
                 "    test_rr_interfaces();")

    proc_c = dst / "kern" / "process" / "proc.c"
    replace_once(proc_c, "static int load_icode(unsigned char *binary, size_t size);",
                 "static int load_icode(unsigned char *binary, size_t size);\n"
                 "void test_rr_check_alloc_proc(struct proc_struct *proc);\n"
                 "void rr_trace_start(void);\n"
                 "void rr_trace_switch(struct proc_struct *prev, struct proc_struct *next);\n"
                 "void rr_trace_exit(struct proc_struct *proc);\n"
                 "void rr_trace_report(void);")
    replace_once(proc_c, "        proc->lab6_priority = 1;",
                 "        proc->lab6_priority = 1;\n"
                 "        test_rr_check_alloc_proc(proc);")
    replace_once(proc_c, "init_main(void *arg)\n{",
                 "init_main(void *arg)\n{\n    rr_trace_start();")
    replace_once(proc_c, '    cprintf("all user-mode processes have quit.\\n");',
                 "    rr_trace_report();\n"
                 '    cprintf("all user-mode processes have quit.\\n");')
    replace_once(proc_c, "        struct proc_struct *prev = current;\n        current = proc;",
                 "        struct proc_struct *prev = current;\n"
                 "        rr_trace_switch(prev, proc);\n"
                 "        current = proc;")
    replace_once(proc_c, "do_exit(int error_code)\n{",
                 "do_exit(int error_code)\n{\n    rr_trace_exit(current);")

    trap_c = dst / "kern" / "trap" / "trap.c"
    replace_once(trap_c, "extern struct mm_struct *check_mm_struct;",
                 "extern struct mm_struct *check_mm_struct;\n"
                 "void rr_trace_tick(struct proc_struct *proc);")
    replace_once(trap_c, "            sched_class_proc_tick(current);",
                 "            sched_class_proc_tick(current);\n"
                 "            rr_trace_tick(current);")

    rr_c = dst / "kern" / "schedule" / "default_sched.c"
    replace_once(rr_c, "#include <default_sched.h>",
                 "#include <default_sched.h>\n\n"
                 "void rr_trace_enqueue(struct proc_struct *proc);\n"
                 "void rr_trace_dequeue(struct proc_struct *proc);")
    replace_once(rr_c, "    rq->proc_num++;",
                 "    rq->proc_num++;\n    rr_trace_enqueue(proc);")
    replace_once(rr_c, "    rq->proc_num--;",
                 "    rq->proc_num--;\n    rr_trace_dequeue(proc);")


def run_command(cmd, cwd, timeout):
    return subprocess.run(
        cmd,
        cwd=cwd,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=timeout,
        check=False,
    )


def build_and_run(tree):
    build = run_command(["make", "-j4", "build-rrbench"], tree, BUILD_TIMEOUT)
    if build.returncode != 0:
        return None, "build failed\n" + build.stdout[-4000:]
    serial_log = tree / "rr_qemu.out"
    qemu = [
        "qemu-system-riscv64", "-machine", "virt", "-nographic",
        "-monitor", "none", "-serial", f"file:{serial_log}", "-bios", "default",
        "-device", "loader,file=bin/ucore.img,addr=0x80200000",
    ]
    proc = subprocess.Popen(qemu, cwd=tree, stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL)
    deadline = time.monotonic() + QEMU_TIMEOUT
    output = ""
    try:
        while time.monotonic() < deadline:
            if serial_log.exists():
                output = serial_log.read_text(encoding="utf-8", errors="replace")
                if "RRTRACE DONE" in output:
                    break
            if proc.poll() is not None:
                break
            time.sleep(0.05)
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
    if serial_log.exists():
        output = serial_log.read_text(encoding="utf-8", errors="replace")
    if "RRTRACE DONE" not in output:
        return output, "QEMU did not reach RRTRACE DONE"
    return output, None


def parse_run(output, time_slice, trial):
    required = [
        "[Lab6 RR] PCB initialization PASS",
        "[Lab6 RR] queue initialization PASS",
        "[Lab6 RR] FIFO order PASS",
        "[Lab6 RR] dequeue consistency PASS",
        "[Lab6 RR] time slice management PASS",
        "[Lab6 RR] proc_tick behavior PASS",
        "[Lab6 RR] empty queue boundary PASS",
        "[Lab6 RR] real timer preemption PASS",
        "[Lab6 RR] process lifecycle PASS",
    ]
    missing = [item for item in required if item not in output]
    starts = {int(pid) for pid in re.findall(r"RRBENCH child_start slot=\d+ pid=(\d+)", output)}
    dones = {int(pid) for pid in re.findall(r"RRBENCH child_done slot=\d+ pid=(\d+)", output)}
    stats = {}
    stat_re = re.compile(
        r"RRSTAT pid=(\d+) ready=(\d+) first=(\d+) exit=(\d+) "
        r"cpu=(\d+) wait=(\d+) dispatch=(\d+)"
    )
    for match in stat_re.finditer(output):
        values = [int(value) for value in match.groups()]
        stats[values[0]] = dict(zip(
            ("pid", "ready", "first", "exit", "cpu", "wait", "dispatch"),
            values,
        ))
    summary_match = re.search(
        r"RRSUM timer_ticks=(\d+) preempt_requests=(\d+) context_switches=(\d+) order=([^\n]*)",
        output,
    )
    if missing or len(starts) != 3 or starts != dones or summary_match is None:
        raise RuntimeError(
            f"missing checks={missing}, starts={starts}, dones={dones}, summary={summary_match is not None}"
        )
    child_stats = [stats[pid] for pid in sorted(starts) if pid in stats]
    if len(child_stats) != 3:
        raise RuntimeError(f"missing child stats: children={starts}, stats={sorted(stats)}")

    cpu_total = sum(item["cpu"] for item in child_stats)
    shares = [item["cpu"] / cpu_total for item in child_stats]
    jain = (sum(shares) ** 2) / (len(shares) * sum(x * x for x in shares))
    responses = [item["first"] - item["ready"] for item in child_stats]
    turnarounds = [item["exit"] - item["ready"] for item in child_stats]
    waits = [item["wait"] for item in child_stats]
    first_ready = min(item["ready"] for item in child_stats)
    last_exit = max(item["exit"] for item in child_stats)
    row = {
        "scheduler": "RR",
        "time_slice_ticks": time_slice,
        "workload": "3x300000000_lcg_iterations",
        "process_count": 3,
        "trial": trial,
        "avg_response_ticks": sum(responses) / len(responses),
        "avg_wait_ticks": sum(waits) / len(waits),
        "avg_turnaround_ticks": sum(turnarounds) / len(turnarounds),
        "context_switch_count": int(summary_match.group(3)),
        "total_completion_ticks": last_exit - first_ready,
        "preempt_requests": int(summary_match.group(2)),
        "cpu_ticks": "/".join(str(item["cpu"]) for item in child_stats),
        "cpu_shares": "/".join(f"{share:.4f}" for share in shares),
        "jain_fairness": jain,
        "dispatch_counts": "/".join(str(item["dispatch"]) for item in child_stats),
        "switch_order": summary_match.group(4).strip(),
    }
    return row


def print_csv(rows):
    fields = list(rows[0])
    print("\n[Lab6 RR performance CSV]")
    writer = csv.DictWriter(sys.stdout, fieldnames=fields, lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)


def print_summary(rows):
    print("\n[Lab6 RR performance summary; unit=ticks]")
    print("slice trials avg_response avg_wait avg_turnaround avg_switches avg_total avg_jain")
    for time_slice in SLICES:
        group = [row for row in rows if row["time_slice_ticks"] == time_slice]
        if not group:
            print(f"{time_slice:>5} {0:>6} SKIP")
            continue
        avg = lambda key: sum(float(row[key]) for row in group) / len(group)
        print(
            f"{time_slice:>5} {len(group):>6} {avg('avg_response_ticks'):>12.3f} "
            f"{avg('avg_wait_ticks'):>8.3f} {avg('avg_turnaround_ticks'):>14.3f} "
            f"{avg('context_switch_count'):>12.3f} {avg('total_completion_ticks'):>9.3f} "
            f"{avg('jain_fairness'):>8.5f}"
        )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--quick", action="store_true", help="run one trial per time slice")
    parser.add_argument("--keep-failed", action="store_true")
    args = parser.parse_args()
    trials = 1 if args.quick else TRIALS
    rows = []
    failures = 0
    for time_slice in SLICES:
        for trial in range(1, trials + 1):
            tmp = Path(tempfile.mkdtemp(prefix=f"lab6_rr_s{time_slice}_t{trial}_"))
            tree = tmp / "code"
            try:
                prepare_tree(tree, time_slice)
                output, error = build_and_run(tree)
                if error:
                    failures += 1
                    result(f"slice={time_slice} trial={trial}", "FAIL", error)
                    if output:
                        print(output[-4000:])
                    continue
                row = parse_run(output, time_slice, trial)
                rows.append(row)
                result(
                    f"slice={time_slice} trial={trial}", "PASS",
                    f"cpu={row['cpu_ticks']} shares={row['cpu_shares']} "
                    f"switches={row['context_switch_count']} total={row['total_completion_ticks']} ticks",
                )
            except Exception as exc:
                failures += 1
                result(f"slice={time_slice} trial={trial}", "FAIL", str(exc))
                if args.keep_failed:
                    print(f"[Lab6 RR host] retained {tmp}")
                    tmp = None
            finally:
                if tmp is not None:
                    shutil.rmtree(tmp, ignore_errors=True)
    expected = len(SLICES) * trials
    if rows:
        print_csv(rows)
        print_summary(rows)
    if failures:
        result("overall", "FAIL", f"{failures}/{expected} runs failed")
        return 1
    result("overall", "PASS", f"{expected}/{expected} isolated runs passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
