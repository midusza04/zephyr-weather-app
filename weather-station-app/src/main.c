#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

int main(void)
{
    printk("Weather Station standalone app start\n");

    while (1) {
        printk("alive\n");
        k_sleep(K_SECONDS(5));
    }

    return 0;
}