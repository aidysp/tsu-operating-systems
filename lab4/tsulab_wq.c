#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/atomic.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Lab 4: Long works in Linux kernel workqueue");

#define NUM_WORKS 5
#define MAX_CONCURRENT_WORKS 2

struct lab_work {
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int completed;
};

static struct workqueue_struct *tsulab_wq;
static struct lab_work *works[NUM_WORKS];
static atomic_t stop_flag = ATOMIC_INIT(0);

static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *item = container_of(work, struct lab_work, work);
    unsigned int stage;

    pr_info("tsulab: [Work %u] Started (total stages: %u)\n", item->id, item->stages);

    for (stage = 0; stage < item->stages; ++stage) {
        if (atomic_read(&stop_flag)) {
            pr_info("tsulab: [Work %u] Cancelled at stage %u/%u\n",
                    item->id, stage + 1, item->stages);
            return;
        }

        pr_info("tsulab: [Work %u] Executing stage %u/%u\n",
                item->id, stage + 1, item->stages);

        msleep(1000);
        item->completed = stage + 1;
    }

    pr_info("tsulab: [Work %u] Finished all %u stages!\n", item->id, item->stages);
}

static int __init tsulab_init(void)
{
    int i;
    unsigned int rnd;

    pr_info("tsulab: Module loading...\n");

    tsulab_wq = alloc_workqueue("tsulab_queue", WQ_UNBOUND, MAX_CONCURRENT_WORKS);
    if (!tsulab_wq) {
        pr_err("tsulab: Failed to allocate workqueue\n");
        return -ENOMEM;
    }

    for (i = 0; i < NUM_WORKS; ++i) {
        works[i] = kmalloc(sizeof(struct lab_work), GFP_KERNEL);
        if (!works[i]) {
            pr_err("tsulab: Failed to allocate memory for work %d\n", i + 1);
            atomic_set(&stop_flag, 1);
            flush_workqueue(tsulab_wq);
            destroy_workqueue(tsulab_wq);
            while (--i >= 0)
                kfree(works[i]);
            return -ENOMEM;
        }

        get_random_bytes(&rnd, sizeof(rnd));
        works[i]->id = i + 1;
        works[i]->stages = (rnd % 4) + 3;
        works[i]->completed = 0;

        INIT_WORK(&works[i]->work, lab_work_handler);
        queue_work(tsulab_wq, &works[i]->work);
    }

    pr_info("tsulab: All %d works queued. Init finished immediately.\n", NUM_WORKS);
    return 0;
}

static void __exit tsulab_exit(void)
{
    int i;

    pr_info("tsulab: Module unloading...\n");

    atomic_set(&stop_flag, 1);
    flush_workqueue(tsulab_wq);

    for (i = 0; i < NUM_WORKS; ++i) {
        if (works[i]) {
            pr_info("tsulab: Summary -> Work %u completed %u/%u stages\n",
                    works[i]->id, works[i]->completed, works[i]->stages);
            kfree(works[i]);
        }
    }

    destroy_workqueue(tsulab_wq);

    pr_info("tsulab: All works finished/cancelled, queue destroyed. Goodbye!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

