#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/statvfs.h>

int main(void) {
    unsigned long long old_total = 0, old_idle = 0;
    unsigned long long ram = 0, available = 0, swap = 0, swap_free = 0;
    unsigned long long value, a, b, c, d, e, f, g, h;
    double freq = 0, uptime = 0;
    char name[32], model[128] = "Unknown";

    FILE *fp = fopen("/proc/cpuinfo", "r");
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp))
            if (sscanf(line, "model name : %[^\n]", model) == 1) break;
        fclose(fp);
    }

    while (1) {
        double cpu = 0;

        fp = fopen("/proc/stat", "r");
        if (fp) {
            fscanf(fp, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &a, &b, &c, &d, &e, &f, &g, &h);
            fclose(fp);

            unsigned long long total = a+b+c+d+e+f+g+h;
            unsigned long long idle = d+e;

            if (old_total && total > old_total)
                cpu = 100.0 * (total-old_total-idle+old_idle) / (total-old_total);

            old_total = total;
            old_idle = idle;
        }

        ram = available = swap = swap_free = 0;
        fp = fopen("/proc/meminfo", "r");
        if (fp) {
            while (fscanf(fp, "%31s %llu kB", name, &value) == 2) {
                if (!strcmp(name, "MemTotal:")) ram = value;
                else if (!strcmp(name, "MemAvailable:")) available = value;
                else if (!strcmp(name, "SwapTotal:")) swap = value;
                else if (!strcmp(name, "SwapFree:")) swap_free = value;
            }
            fclose(fp);
        }

        fp = fopen("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "r");
        if (fp) {
            unsigned long khz;
            if (fscanf(fp, "%lu", &khz) == 1) freq = khz / 1000.0;
            fclose(fp);
        }

        fp = fopen("/proc/uptime", "r");
        if (fp) {
            fscanf(fp, "%lf", &uptime);
            fclose(fp);
        }

        struct statvfs disk = {0};
        statvfs("/", &disk);

        unsigned long long size = disk.f_blocks * disk.f_frsize;
        unsigned long long used = size - disk.f_bfree * disk.f_frsize;

        printf("\033[H\033[JSYSTEM MONITOR\n\n");
        printf("CPU:   %.1f%%\nMODEL: %s\nFREQ:  %.0f MHz\n", cpu, model, freq);
        printf("\nRAM:   %.1f%% (%.0f / %.0f MB)\nFREE:  %.0f MB\n",
               ram ? 100.0 * (ram-available) / ram : 0,
               (ram-available) / 1024.0, ram / 1024.0, available / 1024.0);
        printf("SWAP:  %.0f / %.0f MB\n",
               (swap-swap_free) / 1024.0, swap / 1024.0);
        printf("\nDISK:  %.1f%% (%.1f / %.1f GB)\n",
               size ? 100.0 * used / size : 0,
               used / 1073741824.0, size / 1073741824.0);
        printf("\nUPTIME: %.0f hours, %.0f minutes\n",
               uptime / 3600, (unsigned long)uptime % 3600 / 60.0);
        printf("\nCtrl+C to exit\n");

        sleep(1);
    }
}
