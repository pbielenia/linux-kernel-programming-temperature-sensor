#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>

MODULE_LICENSE("GPL");

int __init thermometer_sensor_init(void);
void __exit thermometer_sensor_exit(void);
ssize_t thermometer_sensor_read(struct file *, char __user *, size_t, loff_t *);
ssize_t thermometer_sensor_write(struct file *, const char __user *, size_t, loff_t *);

static struct proc_dir_entry *thermometer_sensor_proc_dir_entry;

// Must outlive the proc file.
static const struct proc_ops thermometer_sensor_proc_ops = {
    .proc_read = thermometer_sensor_read,
    .proc_write = thermometer_sensor_write,
};

int __init
thermometer_sensor_init(void)
{
    pr_info("thermometer_sensor_init\n");

    // TODO: Turn them into macros for the sake of the kernel's style.
    static const char *kProcFileName = "thermometer_sensor";
    umode_t kProcFileMode = 0666; // read/write for all rw-rw-rw-

    thermometer_sensor_proc_dir_entry = proc_create(kProcFileName, kProcFileMode, NULL, &thermometer_sensor_proc_ops);
    if (thermometer_sensor_proc_dir_entry == NULL)
    {
        pr_err("Failed to create /proc/%s", kProcFileName);
        return -ENOMEM;
    }

    return 0;
}

void __exit thermometer_sensor_exit(void)
{
    pr_info("thermometer_sensor_exit\n");
    proc_remove(thermometer_sensor_proc_dir_entry);
}

ssize_t thermometer_sensor_read(struct file *file_pointer, char __user *user_space_buffer, size_t bytes_to_read, loff_t *read_offset)
{
    pr_info("thermometer_sensor_read\n");

    const char *message = "Hello from /proc!\n";
    const size_t message_length = strlen(message);

    if (*read_offset >= message_length)
    {
        // EOF
        return 0;
    }

    const size_t bytes_left = message_length - *read_offset;
    if (bytes_to_read > bytes_left)
    {
        bytes_to_read = bytes_left;
    }

    if (copy_to_user(user_space_buffer, message + *read_offset, bytes_to_read) != 0)
    {
        pr_err("copy_to_user failed");
        return -EFAULT;
    }

    *read_offset = bytes_to_read;

    return bytes_to_read;
}

ssize_t thermometer_sensor_write(struct file *file_pointer, const char __user *user_space_buffer, size_t bytes_to_write, loff_t *write_offset)
{
    pr_info("thermometer_sensor_write\n");

    char message[64];

    if (bytes_to_write >= sizeof(message))
    {
        pr_err("bytes_to_write is greater than max 63");
        return -EINVAL;
    }

    if (copy_from_user(message, user_space_buffer, bytes_to_write) != 0)
    {
        pr_err("copy_from_user failed");
        return -EFAULT;
    }

    message[bytes_to_write] = '\0';
    pr_info("received: %s\n", message);

    return bytes_to_write;
}

module_init(thermometer_sensor_init);
module_exit(thermometer_sensor_exit);
