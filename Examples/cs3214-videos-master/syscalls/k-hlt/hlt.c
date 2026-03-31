#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

static int __init hm_start(void)
{
    printk(KERN_INFO "CS3214, Entering kernel, before hitting HLT\n");
    __asm__("hlt");
    printk(KERN_INFO "CS3214, Done with HLT execution\n");

    return 0;
}

static void __exit hm_end(void)
{
    printk(KERN_INFO "End CS3214 HLT testing\n");
}

MODULE_LICENSE("GPLv2");
MODULE_AUTHOR("Huaicheng Li");
MODULE_DESCRIPTION("A simple Linux kernel module to test hlt instruction!");
MODULE_VERSION("0.1");

module_init(hm_start);
module_exit(hm_end);
