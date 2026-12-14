#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kyrylo Hunia");
MODULE_DESCRIPTION("Lab 02 hello module for Orange Pi One Plus");
MODULE_VERSION("1.1");

#define COUNT_MIN 1
#define COUNT_MAX 10

static char *name = "Student";
module_param(name, charp, 0444);
MODULE_PARM_DESC(name, "Name printed when the module loads");

static unsigned int count = 1;
module_param(count, uint, 0444);
MODULE_PARM_DESC(count, "How many times to print the greeting (1..10)");

static int __init hello_init(void)
{
    unsigned int i;

    if (!name || name[0] == '\0') {
        pr_err("hello_module: empty name, refusing to load\n");
        return -EINVAL;
    }

    if (count < COUNT_MIN || count > COUNT_MAX) {
        pr_err("hello_module: count=%u is out of range %d..%d\n",
               count, COUNT_MIN, COUNT_MAX);
        return -EINVAL;
    }

    for (i = 0; i < count; i++)
        pr_info("hello_module: [%u/%u] Hello, %s, from kernel space on Orange Pi!\n",
                i + 1, count, name);

    return 0;
}

static void __exit hello_exit(void)
{
    pr_info("hello_module: Goodbye from kernel space on Orange Pi!\n");
}

module_init(hello_init);
module_exit(hello_exit);
