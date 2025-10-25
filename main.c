#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>

MODULE_LICENSE("GPL");

int __init thermometer_sensor_init(void);
void __exit thermometer_sensor_exit(void);

int __init thermometer_sensor_init(void)
{
    pr_info("thermometer_sensor_init\n");
    return 0;
}

void __exit thermometer_sensor_exit(void)
{
    pr_info("thermometer_sensor_exit\n");
}

module_init(thermometer_sensor_init);
module_exit(thermometer_sensor_exit);
