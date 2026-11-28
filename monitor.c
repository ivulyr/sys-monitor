#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/statvfs.h>

int main(void) {
    unsigned long long old_total = 0, old_idle = 0;
    unsigned long long a, b, c, d, e, f, g, h;
    unsigned long long total, idle, ram, available;
    unsigned long long swap, swap_free, value;
    char name[32];

    while (1) {
        FILE *fp = fopen("/proc/stat", "r");

        if (fp) {
            fscanf(fp, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &a, &b, &c, &d, &e, &f, &g, &h);
            fclose(fp);
        }

        total = a+b+c+d+e+f+g+h;
        idle = d+e;

        double cpu = old_total
            ? 100.0 * (total-old_total-idle+old_idle) / (total-old_total)
            : 0;

        old_total = total;
        old_idle = idle;

        ram = available = swap = swap_free = 0;

        fp = fopen("/proc/meminfo", "r");

        if (fp) {
            while (fscanf(fp, "%31s %llu kB", name, &value) == 2) {
                if (!strcmp(name, "MemTotal:")) ram = value;
                if (!strcmp(name, "MemAvailable:")) available = value;
                if (!strcmp(name, "SwapTotal:")) swap = value;
                if (!strcmp(name, "SwapFree:")) swap_free = value;
            }
            fclose(fp);
        }

        struct statvfs disk;
        statvfs("/", &disk);

        unsigned long long disk_total = disk.f_blocks * disk.f_frsize;
        unsigned long long disk_used = disk_total - disk.f_bfree * disk.f_frsize;

        printf("\033[H\033[J");
        printf("SYSTEM MONITOR\n\n");
        printf("CPU:  %.1f%%\n", cpu);
        printf("RAM:  %.1f%% (%.0f / %.0f MB)\n",
               ram ? 100.0 * (ram-available) / ram : 0,
               (ram-available) / 1024.0, ram / 1024.0);
        printf("FREE: %.0f MB\n", available / 1024.0);
        printf("SWAP: %.0f / %.0f MB\n",
               (swap-swap_free) / 1024.0, swap / 1024.0);
        printf("DISK: %.1f%% (%.1f / %.1f GB)\n",
               disk_total ? 100.0 * disk_used / disk_total : 0,
               disk_used / 1073741824.0, disk_total / 1073741824.0);

        printf("\nCtrl+C to exit\n");
        sleep(1);
    }
}