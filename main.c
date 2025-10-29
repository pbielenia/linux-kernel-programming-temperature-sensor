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
static const umode_t proc_file_mode = 0666U;

struct sensor_state {
	int temperature; /* in Celcius */
	int humidity;	 /* in percents */
	int pressure;	 /* in hPa */
};

struct simulation_state {
	s8 temperature_drift;
	s8 humidity_drift;
	s8 pressure_drift;
	bool temperature_min_is_set;
	bool temperature_max_is_set;
	s8 temperature_min;
	s8 temperature_max;
};

static struct sensor_state sensor_state = {
	.temperature = 23,
	.humidity = 55,
	.pressure = 1013,
};

static struct simulation_state simulation_state = {
	.temperature_drift = 2,
	.humidity_drift = 3,
	.pressure_drift = 5,
	.temperature_min_is_set = false,
	.temperature_max_is_set = false,
	.temperature_min = 0,
	.temperature_max = 0,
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

static bool set_temperature_min(int new_value);
static bool set_temperature_max(int new_value);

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

	int command_value;

	if (sscanf(message, "set_temperature=%d", &command_value) == 1) {
		sensor_state.temperature = command_value;
	} else if (sscanf(message, "set_temperature_min=%d", &command_value) ==
		1) {
		if (set_temperature_min(command_value) == false) {
			return -EINVAL;
		}
	} else if (sscanf(message, "set_temperature_max=%d", &command_value) ==
		1) {
		if (set_temperature_max(command_value) == false) {
			return -EINVAL;
		}
	} else {
		pr_warn("could not parse received command: %s\n", message);
		return -EINVAL;
	}

	return bytes_to_write;
}

bool set_temperature_min(int new_value) {
	if (simulation_state.temperature_max_is_set &&
		new_value > simulation_state.temperature_max) {
		pr_warn("Tried setting `set_temperature_min=%d`, which "
			"is greater than the currently set "
			"`set_temperature_max=%d`",
			new_value, simulation_state.temperature_max);
		return false;
	}

	if (sensor_state.temperature < new_value) {
		sensor_state.temperature = new_value;
	}

	simulation_state.temperature_min = new_value;
	simulation_state.temperature_min_is_set = true;

	return true;
}

bool set_temperature_max(int new_value) {
	if (simulation_state.temperature_min_is_set &&
		new_value < simulation_state.temperature_min) {
		pr_warn("Tried setting `set_temperature_max=%d`, which "
			"is lower than the currently set "
			"`set_temperature_min=%d`",
			new_value, simulation_state.temperature_min);
		return false;
	}

	if (sensor_state.temperature > new_value) {
		sensor_state.temperature = new_value;
	}

	simulation_state.temperature_max = new_value;
	simulation_state.temperature_max_is_set = true;

	return true;
}

int thermometer_sensor_show(struct seq_file* seq_file, void*) {
	struct sensor_state* state = seq_file->private;

	int new_temperature = state->temperature +
		get_random_value(simulation_state.temperature_drift);
	if (simulation_state.temperature_min_is_set &&
		new_temperature < simulation_state.temperature_min) {
		new_temperature = simulation_state.temperature_min;
	}
	if (simulation_state.temperature_max_is_set &&
		new_temperature > simulation_state.temperature_max) {
		new_temperature = simulation_state.temperature_max;
	}
	state->temperature = new_temperature;

	state->humidity += get_random_value(simulation_state.humidity_drift);
	state->pressure += get_random_value(simulation_state.pressure_drift);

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

	thermometer_sensor_proc_dir_entry = proc_create(PROC_FILENAME,
		proc_file_mode, NULL, &thermometer_sensor_proc_ops);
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
