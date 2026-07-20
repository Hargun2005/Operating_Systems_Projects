#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


int main(void) {
    long cores = sysconf(_SC_NPROCESSORS_ONLN);

    printf("This machine has %ld cores.\n", cores);

    if (cores < 1){
        return 1;
    }

    return 0;
}

// #define MAX_CORES 256

// typedef struct {
//     int physical_id;
//     int core_id;
// } Core;

// int main() {
//     FILE *fp = fopen("/proc/cpuinfo", "r");
//     if (!fp) {
//         perror("Failed to open /proc/cpuinfo");
//         return 1;
//     }

//     Core cores[MAX_CORES];
//     int core_count = 0;

//     char line[256];
//     int physical_id = -1, core_id = -1;

//     while (fgets(line, sizeof(line), fp)) {
//         if (sscanf(line, "physical id : %d", &physical_id) == 1) continue;
//         if (sscanf(line, "core id : %d", &core_id) == 1) continue;

//         // blank line = end of one processor entry
//         if (strcmp(line, "\n") == 0) {
//             if (physical_id != -1 && core_id != -1) {
//                 int found = 0;
//                 for (int i = 0; i < core_count; i++) {
//                     if (cores[i].physical_id == physical_id &&
//                         cores[i].core_id == core_id) {
//                         found = 1;
//                         break;
//                     }
//                 }

//                 if (!found && core_count < MAX_CORES) {
//                     cores[core_count].physical_id = physical_id;
//                     cores[core_count].core_id = core_id;
//                     core_count++;
//                 }
//             }

//             physical_id = -1;
//             core_id = -1;
//         }
//     }

//     fclose(fp);

//     printf("This machine has %d cores.\n", core_count);
//     return 0;
// }