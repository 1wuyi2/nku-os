#include <defs.h>
#include <assert.h>
#include <clock.h>
#include <default_sched.h>
#include <list.h>
#include <proc.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>

#define RR_TRACE_PROCS 64
#define RR_TRACE_ORDER 256

struct rr_trace_stat {
    int pid;
    size_t ready_tick;
    size_t first_run_tick;
    size_t exit_tick;
    size_t last_enqueue_tick;
    size_t cpu_ticks;
    size_t wait_ticks;
    unsigned int dispatches;
    bool ready_seen;
    bool first_run_seen;
};

static struct rr_trace_stat rr_stats[RR_TRACE_PROCS];
static int rr_order[RR_TRACE_ORDER];
static unsigned int rr_order_count;
static unsigned int rr_context_switches;
static unsigned int rr_timer_ticks;
static unsigned int rr_preempt_requests;
static bool rr_trace_active;

static struct rr_trace_stat *
rr_stat(int pid, bool create)
{
    struct rr_trace_stat *empty = NULL;
    for (int i = 0; i < RR_TRACE_PROCS; i++)
    {
        if (rr_stats[i].pid == pid)
        {
            return &rr_stats[i];
        }
        if (empty == NULL && rr_stats[i].pid == 0)
        {
            empty = &rr_stats[i];
        }
    }
    if (create && empty != NULL)
    {
        empty->pid = pid;
        return empty;
    }
    return NULL;
}

static void
rr_mock_proc(struct proc_struct *proc, int pid, int time_slice)
{
    memset(proc, 0, sizeof(*proc));
    proc->pid = pid;
    proc->state = PROC_RUNNABLE;
    proc->time_slice = time_slice;
    list_init(&proc->run_link);
}

static bool
rr_queue_is(struct run_queue *rq, struct proc_struct **expected, int count)
{
    int seen = 0;
    list_entry_t *le = list_next(&rq->run_list);
    while (le != &rq->run_list && seen < count)
    {
        if (le2proc(le, run_link) != expected[seen])
        {
            return 0;
        }
        seen++;
        le = list_next(le);
    }
    return seen == count && le == &rq->run_list && rq->proc_num == count;
}

static void
rr_result(const char *name, bool ok)
{
    cprintf("[Lab6 RR] %s %s\n", name, ok ? "PASS" : "FAIL");
}

void
test_rr_interfaces(void)
{
    struct run_queue rq;
    struct proc_struct p1, p2, p3;
    struct proc_struct *order[3];

    memset(&rq, 0, sizeof(rq));
    default_sched_class.init(&rq);
    rr_result("queue initialization",
              list_empty(&rq.run_list) && rq.proc_num == 0 &&
              rq.max_time_slice == MAX_TIME_SLICE);

    rr_mock_proc(&p1, 101, 0);
    int retained_slice = MAX_TIME_SLICE > 1 ? MAX_TIME_SLICE - 1 : MAX_TIME_SLICE;
    rr_mock_proc(&p2, 102, retained_slice);
    rr_mock_proc(&p3, 103, MAX_TIME_SLICE + 1);
    default_sched_class.enqueue(&rq, &p1);
    default_sched_class.enqueue(&rq, &p2);
    default_sched_class.enqueue(&rq, &p3);
    order[0] = &p1;
    order[1] = &p2;
    order[2] = &p3;
    bool fifo_ok = rr_queue_is(&rq, order, 3) &&
                   default_sched_class.pick_next(&rq) == &p1 &&
                   rr_queue_is(&rq, order, 3);
    default_sched_class.dequeue(&rq, &p1);
    default_sched_class.enqueue(&rq, &p1);
    order[0] = &p2;
    order[1] = &p3;
    order[2] = &p1;
    fifo_ok = fifo_ok && rr_queue_is(&rq, order, 3) &&
              default_sched_class.pick_next(&rq) == &p2;
    rr_result("FIFO order", fifo_ok);

    default_sched_class.dequeue(&rq, &p3);
    order[0] = &p2;
    order[1] = &p1;
    bool dequeue_ok = list_empty(&p3.run_link) &&
                      rr_queue_is(&rq, order, 2);
    default_sched_class.dequeue(&rq, &p2);
    default_sched_class.dequeue(&rq, &p1);
    dequeue_ok = dequeue_ok && list_empty(&p1.run_link) &&
                 list_empty(&p2.run_link) && list_empty(&rq.run_list) &&
                 rq.proc_num == 0;
    rr_result("dequeue consistency", dequeue_ok);

    rr_mock_proc(&p1, 101, 0);
    rr_mock_proc(&p2, 102, retained_slice);
    rr_mock_proc(&p3, 103, MAX_TIME_SLICE + 1);
    default_sched_class.enqueue(&rq, &p1);
    default_sched_class.enqueue(&rq, &p2);
    default_sched_class.enqueue(&rq, &p3);
    bool slice_ok = p1.time_slice == MAX_TIME_SLICE &&
                    p2.time_slice == retained_slice &&
                    p3.time_slice == MAX_TIME_SLICE;
    default_sched_class.dequeue(&rq, &p1);
    default_sched_class.dequeue(&rq, &p2);
    default_sched_class.dequeue(&rq, &p3);
    rr_result("time slice management", slice_ok);

    rr_mock_proc(&p1, 101, 2);
    p1.need_resched = 1;
    default_sched_class.proc_tick(&rq, &p1);
    bool tick_ok = p1.time_slice == 1 && p1.need_resched == 1;
    p1.need_resched = 0;
    default_sched_class.proc_tick(&rq, &p1);
    tick_ok = tick_ok && p1.time_slice == 0 && p1.need_resched == 1;
    default_sched_class.proc_tick(&rq, &p1);
    tick_ok = tick_ok && p1.time_slice == 0 && p1.need_resched == 1;
    rr_result("proc_tick behavior", tick_ok);
    rr_result("empty queue boundary",
              default_sched_class.pick_next(&rq) == NULL && rq.proc_num == 0);
    cprintf("[Lab6 RR] invalid-operation assertions SKIP - expected kernel assertions are not run in the shared test boot\n");
}

void
test_rr_check_alloc_proc(struct proc_struct *proc)
{
    static bool checked;
    if (checked)
    {
        return;
    }
    checked = 1;
    bool ok = proc->rq == NULL && list_empty(&proc->run_link) &&
              proc->time_slice == 0 &&
              proc->lab6_run_pool.left == NULL &&
              proc->lab6_run_pool.right == NULL &&
              proc->lab6_run_pool.parent == NULL &&
              proc->lab6_stride == 0 && proc->lab6_priority == 1;
    rr_result("PCB initialization", ok);
}

void
rr_trace_start(void)
{
    memset(rr_stats, 0, sizeof(rr_stats));
    memset(rr_order, 0, sizeof(rr_order));
    rr_order_count = rr_context_switches = 0;
    rr_timer_ticks = rr_preempt_requests = 0;
    rr_trace_active = 1;
}

void
rr_trace_enqueue(struct proc_struct *proc)
{
    if (!rr_trace_active || proc->pid < 2)
    {
        return;
    }
    struct rr_trace_stat *s = rr_stat(proc->pid, 1);
    if (s != NULL)
    {
        if (!s->ready_seen)
        {
            s->ready_tick = ticks;
            s->ready_seen = 1;
        }
        s->last_enqueue_tick = ticks;
    }
}

void
rr_trace_dequeue(struct proc_struct *proc)
{
    if (!rr_trace_active || proc->pid < 2)
    {
        return;
    }
    struct rr_trace_stat *s = rr_stat(proc->pid, 1);
    if (s != NULL && ticks >= s->last_enqueue_tick)
    {
        s->wait_ticks += ticks - s->last_enqueue_tick;
    }
}

void
rr_trace_tick(struct proc_struct *proc)
{
    if (!rr_trace_active)
    {
        return;
    }
    rr_timer_ticks++;
    if (proc->pid >= 2)
    {
        struct rr_trace_stat *s = rr_stat(proc->pid, 1);
        if (s != NULL)
        {
            s->cpu_ticks++;
        }
        if (proc->time_slice == 0 && proc->need_resched)
        {
            rr_preempt_requests++;
        }
    }
}

void
rr_trace_switch(struct proc_struct *prev, struct proc_struct *next)
{
    if (!rr_trace_active || prev == next)
    {
        return;
    }
    rr_context_switches++;
    if (next->pid >= 2)
    {
        struct rr_trace_stat *s = rr_stat(next->pid, 1);
        if (s != NULL)
        {
            if (!s->first_run_seen)
            {
                s->first_run_tick = ticks;
                s->first_run_seen = 1;
            }
            s->dispatches++;
        }
        if (rr_order_count < RR_TRACE_ORDER)
        {
            rr_order[rr_order_count++] = next->pid;
        }
    }
}

void
rr_trace_exit(struct proc_struct *proc)
{
    if (!rr_trace_active || proc->pid < 2)
    {
        return;
    }
    struct rr_trace_stat *s = rr_stat(proc->pid, 1);
    if (s != NULL)
    {
        s->exit_tick = ticks;
    }
}

void
rr_trace_report(void)
{
    rr_trace_active = 0;
    rr_result("real timer preemption",
              rr_timer_ticks > 0 && rr_preempt_requests > 0 &&
              rr_context_switches > 0);
    cprintf("RRSUM timer_ticks=%u preempt_requests=%u context_switches=%u order=",
            rr_timer_ticks, rr_preempt_requests, rr_context_switches);
    for (unsigned int i = 0; i < rr_order_count; i++)
    {
        cprintf("%s%d", i == 0 ? "" : ",", rr_order[i]);
    }
    cprintf("\n");
    for (int i = 0; i < RR_TRACE_PROCS; i++)
    {
        struct rr_trace_stat *s = &rr_stats[i];
        if (s->pid >= 2)
        {
            cprintf("RRSTAT pid=%d ready=%lu first=%lu exit=%lu cpu=%lu wait=%lu dispatch=%u\n",
                    s->pid, (unsigned long)s->ready_tick,
                    (unsigned long)s->first_run_tick,
                    (unsigned long)s->exit_tick,
                    (unsigned long)s->cpu_ticks,
                    (unsigned long)s->wait_ticks, s->dispatches);
        }
    }
    cprintf("RRTRACE DONE\n");
}
