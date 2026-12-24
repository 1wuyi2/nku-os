#!/usr/bin/env python3
"""Run Lab6 scheduling policy checks and workloads in isolated QEMU builds."""
import argparse
import os
from pathlib import Path
import re
import selectors
import shlex
import shutil
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
NAMES = ("rr", "stride", "fcfs", "mlfq", "sjf", "srtf", "hrrn", "cfs")


def run_qemu(tree, timeout):
    command = shlex.split(os.environ.get("QEMU", "qemu-system-riscv64"))
    command += [
        "-machine", "virt", "-nographic", "-monitor", "none", "-bios", "default",
        "-device", "loader,file=bin/ucore.img,addr=0x80200000",
    ]
    with subprocess.Popen(command, cwd=tree, stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as proc:
        try:
            with selectors.DefaultSelector() as selector:
                selector.register(proc.stdout, selectors.EVENT_READ)
                deadline = time.monotonic() + timeout
                output = bytearray()
                while time.monotonic() < deadline:
                    if not selector.select(max(0, deadline - time.monotonic())):
                        break
                    data = os.read(proc.stdout.fileno(), 65536)
                    if not data:
                        break
                    output.extend(data)
                    if b"init check memory pass" in output:
                        break
                return output.decode(errors="replace").replace("\r", "")
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait()


def run_policy(name, target, timeout):
    with tempfile.TemporaryDirectory(prefix=f"lab6-{name}-") as temp:
        tree = Path(temp) / "code"
        shutil.copytree(ROOT, tree, ignore=shutil.ignore_patterns(
            "bin", "obj", ".git", "__pycache__", "*.log", "*.out"))
        sched = tree / "kern/schedule/sched.c"
        text = sched.read_text(encoding="utf-8")
        marker = '    cprintf("sched class: %s\\n", sched_class->name);'
        if text.count(marker) != 1:
            raise RuntimeError("scheduler initialization hook is missing or ambiguous")
        sched.write_text('#include "../../tools/test_schedulers.c"\n' +
                         text.replace(marker, marker +
                                      "\n    test_scheduler_extensions(sched_class);"),
                         encoding="utf-8")
        if target == "scheduler_workload":
            shutil.copy2(ROOT / "tools/scheduler_workload.c",
                         tree / "user/scheduler_workload.c")
        build = subprocess.run(["make", "-j4", f"build-{target}", f"SCHED={name}"],
                               cwd=tree, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, timeout=180)
        if build.returncode:
            raise RuntimeError(build.stdout)
        output = run_qemu(tree, timeout)
        expected = "RR" if name == "rr" else name
        required = [f"sched class: {expected}_scheduler",
                    f"[{name}] model ticks:", f"[{name}] simultaneous ticks:",
                    "init check memory pass"]
        if name != "rr":
            required.append(f"[{name}] " + {
                "stride": "wrap/priority/heap/tick PASS",
                "fcfs": "arrival order/empty queue/no timer preemption PASS",
                "mlfq": "FIFO/demotion/preemption/boost/wakeup PASS",
                "sjf": "shortest/FIFO/non-preemption PASS",
                "srtf": "arrival/tie/preemption/resume/overrun PASS",
                "hrrn": "fractional ratio/aging/requeue PASS",
                "cfs": "weights/wakeup/preemption PASS",
            }[name])
        if target == "scheduler_workload":
            required.append("scheduler workload PASS")
        if target == "scheduler_workload" and name in ("sjf", "srtf"):
            events = re.findall(r"start job [0-2]|parent waiting", output)
            if name == "sjf" and events != [
                "parent waiting", "start job 1", "start job 2", "start job 0"
            ]:
                raise RuntimeError(output)
            if name == "srtf" and events[:2] != ["start job 1", "parent waiting"]:
                raise RuntimeError(output)
            print(f"[{name}] user events: {', '.join(events)}", flush=True)
        if any(line not in output for line in required):
            raise RuntimeError(output)
        for line in output.splitlines():
            if line.startswith(("sched class:", f"[{name}]", "scheduler workload PASS")):
                print(line, flush=True)
        if target == "priority":
            counts = [int(n) for n in re.findall(r"main: pid \d+, acc (\d+)", output)]
            if len(counts) != 5 or counts[0] <= 0 or any(
                a > b for a, b in zip(counts, counts[1:])
            ) or counts[-1] < 2 * counts[0]:
                raise RuntimeError(output)
            print(f"[{name}] priority.c counts={counts} PASS", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("policy", choices=(*NAMES, "all"), nargs="?", default="all")
    parser.add_argument("--timeout", type=float, default=25)
    args = parser.parse_args()
    for name in NAMES if args.policy == "all" else (args.policy,):
        run_policy(name, "scheduler_workload", args.timeout)
        if name in ("stride", "cfs"):
            run_policy(name, "priority", args.timeout)
    print("LAB6 SCHEDULER TESTS PASS")


if __name__ == "__main__":
    main()
