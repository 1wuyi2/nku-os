#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

//lab6 function3 2413581
#define BIG_STRIDE 0x7fffffffU

static int
proc_stride_comp_f(void *a, void *b)
{
    uint32_t left = le2proc((skew_heap_entry_t *)a, lab6_run_pool)->lab6_stride;
    uint32_t right = le2proc((skew_heap_entry_t *)b, lab6_run_pool)->lab6_stride;
    return left == right ? 0 : (left - right > BIG_STRIDE ? -1 : 1);
}

static void
stride_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
    rq->lab6_run_pool = NULL;
    rq->stride_clock = 0;
}

static void
stride_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == NULL);
    uint64_t key = proc->stride_stamp +
                   (uint32_t)(proc->lab6_stride - (uint32_t)proc->stride_stamp);
    if (key < rq->stride_clock)
    {
        proc->lab6_stride = (uint32_t)rq->stride_clock;
        proc->stride_stamp = rq->stride_clock;
    }
    rq->lab6_run_pool = skew_heap_insert(rq->lab6_run_pool,
                                       &proc->lab6_run_pool, proc_stride_comp_f);
    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }
    proc->rq = rq;
    rq->proc_num++;
}

static void
stride_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq && rq->proc_num > 0);
    rq->lab6_run_pool = skew_heap_remove(rq->lab6_run_pool,
                                       &proc->lab6_run_pool, proc_stride_comp_f);
    skew_heap_init(&proc->lab6_run_pool);
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
stride_pick_next(struct run_queue *rq)
{
    if (rq->lab6_run_pool == NULL)
    {
        return NULL;
    }
    struct proc_struct *proc = le2proc(rq->lab6_run_pool, lab6_run_pool);
    uint32_t priority = proc->lab6_priority ? proc->lab6_priority : 1;
    uint32_t step = BIG_STRIDE / priority;
    rq->stride_clock += (uint32_t)(proc->lab6_stride - (uint32_t)rq->stride_clock);
    proc->stride_stamp = rq->stride_clock;
    // The framework immediately dequeues the selected root.
    proc->lab6_stride += step ? step : 1;
    return proc;
}

static void
stride_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }
    if (proc->time_slice == 0)
    {
        proc->need_resched = 1;
    }
}

struct sched_class stride_sched_class = {
    .name = "stride_scheduler",
    .init = stride_init,
    .enqueue = stride_enqueue,
    .dequeue = stride_dequeue,
    .pick_next = stride_pick_next,
    .proc_tick = stride_proc_tick,
};
