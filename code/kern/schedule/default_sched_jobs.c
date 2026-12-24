// Lab6 Challenges 1 and 2, 2411302
#include <assert.h>
#include <default_sched.h>
#include <proc.h>

static void
jobs_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
    rq->service_clock = rq->min_vruntime = 0;
}

// A strict ordering keeps FIFO order among equal keys. HRRN has no static key.
typedef bool (*before_fn)(struct proc_struct *, struct proc_struct *);

static void
insert_job(struct run_queue *rq, struct proc_struct *proc, before_fn before)
{
    assert(proc->rq == NULL && list_empty(&proc->run_link));
    list_entry_t *head = &rq->run_list, *pos = head;
    if (before != NULL)
    {
        for (pos = list_next(head); pos != head; pos = list_next(pos))
        {
            if (before(proc, le2proc(pos, run_link)))
                break;
        }
    }
    list_add_before(pos, &proc->run_link);
    proc->rq = rq;
    rq->proc_num++;
}

static void
jobs_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq && !list_empty(&proc->run_link) && rq->proc_num > 0);
    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
jobs_first(struct run_queue *rq)
{
    return list_empty(&rq->run_list) ? NULL :
           le2proc(list_next(&rq->run_list), run_link);
}

static bool
shorter_job(struct proc_struct *a, struct proc_struct *b)
{
    return a->service_ticks < b->service_ticks;
}

static void
sjf_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    insert_job(rq, proc, shorter_job);
}

static void
sjf_tick(struct run_queue *rq, struct proc_struct *proc)
{
    // Non-preemptive: wait for blocking, yielding or exit.
}

struct sched_class sjf_sched_class = {
    .name = "sjf_scheduler",
    .init = jobs_init,
    .enqueue = sjf_enqueue,
    .dequeue = jobs_dequeue,
    .pick_next = jobs_first,
    .proc_tick = sjf_tick,
};

static bool
less_remaining(struct proc_struct *a, struct proc_struct *b)
{
    return a->remaining_ticks < b->remaining_ticks;
}

static void
srtf_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    insert_job(rq, proc, less_remaining);
}

static bool
srtf_preempts(struct proc_struct *running, struct proc_struct *woken)
{
    return less_remaining(woken, running);
}

static void
srtf_tick(struct run_queue *rq, struct proc_struct *proc)
{
    // A hint is not a deadline. Renew the estimate if the job overruns it.
    if (proc->remaining_ticks > 0)
        proc->remaining_ticks--;
    if (proc->remaining_ticks == 0)
        proc->remaining_ticks = proc->service_ticks;
    struct proc_struct *next = jobs_first(rq);
    if (next != NULL && less_remaining(next, proc))
        proc->need_resched = 1;
}

struct sched_class srtf_sched_class = {
    .name = "srtf_scheduler",
    .init = jobs_init,
    .enqueue = srtf_enqueue,
    .dequeue = jobs_dequeue,
    .pick_next = jobs_first,
    .proc_tick = srtf_tick,
    .preempts = srtf_preempts,
};

static void
hrrn_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    proc->ready_since = rq->service_clock;
    insert_job(rq, proc, NULL);
}

static struct proc_struct *
hrrn_pick_next(struct run_queue *rq)
{
    struct proc_struct *best = NULL;
    list_entry_t *head = &rq->run_list;
    for (list_entry_t *pos = list_next(head); pos != head; pos = list_next(pos))
    {
        struct proc_struct *p = le2proc(pos, run_link);
        // Compare 1 + wait/service exactly, including long waits on RV64.
        if (best == NULL ||
            (__uint128_t)(rq->service_clock - p->ready_since) * best->service_ticks >
            (__uint128_t)(rq->service_clock - best->ready_since) * p->service_ticks)
            best = p;
    }
    return best;
}

static void
hrrn_tick(struct run_queue *rq, struct proc_struct *proc)
{
    rq->service_clock++;
}

struct sched_class hrrn_sched_class = {
    .name = "hrrn_scheduler",
    .init = jobs_init,
    .enqueue = hrrn_enqueue,
    .dequeue = jobs_dequeue,
    .pick_next = hrrn_pick_next,
    .proc_tick = hrrn_tick,
};

static bool
less_vruntime(struct proc_struct *a, struct proc_struct *b)
{
    return a->vruntime < b->vruntime;
}

static void
cfs_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    // A new or sleeping task cannot bank CPU time while off the queue.
    if (proc->vruntime < rq->min_vruntime)
        proc->vruntime = rq->min_vruntime;
    insert_job(rq, proc, less_vruntime);
}

static void
cfs_tick(struct run_queue *rq, struct proc_struct *proc)
{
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
}

struct sched_class cfs_sched_class = {
    .name = "cfs_scheduler",
    .init = jobs_init,
    .enqueue = cfs_enqueue,
    .dequeue = jobs_dequeue,
    .pick_next = jobs_first,
    .proc_tick = cfs_tick,
};
