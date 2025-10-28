// SPDX-License-Identifier: GPL-2.0

#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/random.h>
#include <linux/types.h>

#define PROC_FILENAME "thermometer_sensor"

/* -------------------------------------------------------------------------
 * Module-wide variables and constants
 * ------------------------------------------------------------------------- */
/* Simulated temperature drift to emulate gradual change in readings between
 * subsequent /proc reads. */
#define TEMPERATURE_DRIFT 2
#define HUMIDITY_DRIFT 3
#define PRESSURE_DRIFT 5

/* TODO: Don't they need to be initialized? */
struct sensor_state {
	int temperature; /* in Celcius */
	int humidity;	 /* in percents */
	int pressure;	 /* in hPa */
};

static struct sensor_state sensor_state = {
	.temperature = 23,
	.humidity = 55,
	.pressure = 1013,
};

/* -------------------------------------------------------------------------
 * Function prototypes
 * ------------------------------------------------------------------------- */
static int __init thermometer_sensor_init(void);
static void __exit thermometer_sensor_exit(void);
static int thermometer_sensor_show(struct seq_file*, void*);
static int thermometer_sensor_open(struct inode*, struct file*);
static ssize_t thermometer_sensor_write(
	struct file*, const char __user*, size_t, loff_t*);

static int get_random_value(u8 range);

/* -------------------------------------------------------------------------
 * /proc interface state and operations
 * ------------------------------------------------------------------------- */
static struct proc_dir_entry* thermometer_sensor_proc_dir_entry;

/* Must outlive the proc file. */
static const struct proc_ops thermometer_sensor_proc_ops = {
	.proc_open = thermometer_sensor_open,
	.proc_read = seq_read,
	.proc_write = thermometer_sensor_write,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

/* -------------------------------------------------------------------------
 * /proc interface implementation
 * ------------------------------------------------------------------------- */
int thermometer_sensor_open(struct inode* inode, struct file* file) {
	return single_open(file, thermometer_sensor_show, &sensor_state);
}

ssize_t thermometer_sensor_write(struct file* file,
	const char __user* user_space_buffer, size_t bytes_to_write,
	loff_t* write_offset) {
	pr_info("thermometer_sensor_write\n");

	char message[64];

	if (bytes_to_write >= sizeof(message)) {
		pr_err("bytes_to_write is greater than max 63");
		return -EINVAL;
	}

	if (copy_from_user(message, user_space_buffer, bytes_to_write) != 0) {
		pr_err("copy_from_user failed");
		return -EFAULT;
	}

	message[bytes_to_write] = '\0';
	pr_info("received: %s\n", message);

	return bytes_to_write;
}

int thermometer_sensor_show(struct seq_file* seq_file, void*) {
	struct sensor_state* state = seq_file->private;

	state->temperature += get_random_value(TEMPERATURE_DRIFT);
	state->humidity += get_random_value(HUMIDITY_DRIFT);
	state->pressure += get_random_value(PRESSURE_DRIFT);

	seq_printf(seq_file, "temperature = %d°C\n", state->temperature);
	seq_printf(seq_file, "humidity = %d%%\n", state->humidity);
	seq_printf(seq_file, "pressure = %d hPa\n", state->pressure);

	return 0;
}

s32 get_random_value(u8 range) {
	if (range == 0) {
		return 0;
	}

	u32 random = get_random_u32_below((range * 2U) + 1U);
	return (s32)random - range;
}

/* -------------------------------------------------------------------------
 * Module init/exit
 * ------------------------------------------------------------------------- */
int __init thermometer_sensor_init(void) {
	pr_info("thermometer_sensor_init\n");

	/* TODO: Turn them into macros for the sake of the kernel's style. */
	umode_t kProcFileMode = 0666; /* read/write for all rw-rw-rw- */

	thermometer_sensor_proc_dir_entry = proc_create(PROC_FILENAME,
		kProcFileMode, NULL, &thermometer_sensor_proc_ops);
	if (thermometer_sensor_proc_dir_entry == NULL) {
		pr_err("Failed to create /proc/%s", PROC_FILENAME);
		return -ENOMEM;
	}

	return 0;
}

void __exit thermometer_sensor_exit(void) {
	pr_info("thermometer_sensor_exit\n");
	proc_remove(thermometer_sensor_proc_dir_entry);
}

module_init(thermometer_sensor_init);
module_exit(thermometer_sensor_exit);

/* -------------------------------------------------------------------------
 * Module metadata
 * ------------------------------------------------------------------------- */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Pierre Dolas");
MODULE_DESCRIPTION("Dummy thermometer /proc driver");
MODULE_VERSION("1.0");
