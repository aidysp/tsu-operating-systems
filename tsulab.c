#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/ktime.h>

#define PROCFS_NAME "tsulab"

/* Целевая дата: 1 января 2027 года 00:00:00 UTC (Unix timestamp) */
#define TARGET_TIMESTAMP 1798761600LL

static struct proc_dir_entry *proc_file;

static ssize_t procfile_read(struct file *file, char __user *buffer,
                            size_t buffer_length, loff_t *offset)
{
    char message[128];
    size_t msg_len;
    size_t length;
    time64_t now;
    s64 diff;

    /* Возвращаем 0 при повторном чтении (признак конца файла EOF) */
    if (*offset != 0)
        return 0;

    /* Получаем текущее системное время в секундах */
    now = ktime_get_real_seconds();
    diff = TARGET_TIMESTAMP - now;

    if (diff > 0) {
        msg_len = snprintf(message, sizeof(message),
                           "Seconds remaining until 2027: %lld\n", diff);
    } else {
        msg_len = snprintf(message, sizeof(message),
                           "The target date has already passed!\n");
    }

    length = min(msg_len, buffer_length);

    if (copy_to_user(buffer, message, length))
        return -EFAULT;

    *offset += length;
    return length;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};
#else
static const struct file_operations proc_file_ops = {
    .read = procfile_read,
};
#endif

static int __init tsulab_init(void)
{
    proc_file = proc_create(PROCFS_NAME, 0644, NULL, &proc_file_ops);
    if (!proc_file) {
        pr_err("Failed to create /proc/%s\n", PROCFS_NAME);
        return -ENOMEM;
    }

    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void)
{
    proc_remove(proc_file);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("TSU Student");
MODULE_DESCRIPTION("TSU Operating Systems Lab 3 Kernel Module");

