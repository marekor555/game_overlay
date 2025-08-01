#include <stdio.h>
#include <sys/sysinfo.h>
#include <unistd.h>
#include <pthread.h>

#include "raylib.h"

typedef unsigned long long ullong;

float CPU_LOAD = 0.0;
pthread_mutex_t cpu_mutex = PTHREAD_MUTEX_INITIALIZER;

void get_cpu_load() {
	unsigned long long user, nice, system, idle_time, iowait, irq, softirq, steal;
	char line[256];

	FILE *fp = fopen("/proc/stat", "r");
	fgets(line, 256, fp);
	fclose(fp);

    sscanf(line, "cpu  %llu %llu %llu %llu %llu %llu %llu %llu",
           &user, &nice, &system, &idle_time, &iowait, &irq, &softirq, &steal);
	const ullong prev_total = user + nice + system + irq + softirq + steal;
	const ullong prev_idle = idle_time + iowait;

	sleep(1);

	fp = fopen("/proc/stat", "r");
	fgets(line, 256, fp);
	fclose(fp);

	sscanf(line, "cpu  %llu %llu %llu %llu %llu %llu %llu %llu",
           &user, &nice, &system, &idle_time, &iowait, &irq, &softirq, &steal);
	const ullong total = user + nice + system + irq + softirq + steal;
	const ullong idle = idle_time + iowait;

	pthread_mutex_lock(&cpu_mutex);
	CPU_LOAD = (float)(total - prev_total) / (float)(total - prev_total + idle - prev_idle);
	pthread_mutex_unlock(&cpu_mutex);

}

unsigned long get_used_ram() {
	FILE *fp = fopen("/proc/meminfo", "r");
	char line[256];
	unsigned long total = 0, free = 0, buffers = 0, cached = 0, sreclaimable = 0, shmem = 0;

	while (fgets(line, sizeof(line), fp)) {
		sscanf(line, "MemTotal: %lu kB", &total);
		sscanf(line, "MemFree: %lu kB", &free);
		sscanf(line, "Buffers: %lu kB", &buffers);
		sscanf(line, "Cached: %lu kB", &cached);
		sscanf(line, "SReclaimable: %lu kB", &sreclaimable);
		sscanf(line, "Shmem: %lu kB", &shmem);
	}
	fclose(fp);

	const unsigned long cached_total = cached + sreclaimable - shmem;
	const unsigned long used = total - free - buffers - cached_total;
	return used * 1024;
}

unsigned long get_total_ram() {
	FILE *fp = fopen("/proc/meminfo", "r");
	char line[256];
	unsigned long total = 0;

	while (fgets(line, sizeof(line), fp)) {
		sscanf(line, "MemTotal: %lu kB", &total);
	}
	fclose(fp);
	return total * 1024;
}

void* cpu_load_thread(void* arg) {
	while(1) {
		get_cpu_load();
	}
}

int main(void) {

	pthread_t cpu_thread;

	if (pthread_create(&cpu_thread, NULL, cpu_load_thread, NULL) != 0) {
		perror("pthread_create");
		return 1;
	}

	SetConfigFlags(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TOPMOST | FLAG_WINDOW_MOUSE_PASSTHROUGH | FLAG_WINDOW_TRANSPARENT);
	InitWindow(400, 80, "game overlay");
	SetWindowPosition(0,0);
	SetTargetFPS(60);

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground((Color){ 0, 0, 0, 150});
		char buffer[100];
		pthread_mutex_lock(&cpu_mutex);
		sprintf(buffer, "CPU LOAD: %.2f%%", CPU_LOAD * 100);
		pthread_mutex_unlock(&cpu_mutex);
		DrawText(buffer, 10, 10, 20, RED);

		unsigned long total = get_total_ram();
		unsigned long used = get_used_ram();
		sprintf(buffer, "RAM USAGE: %.2f%%", (float)used / (float)total * 100);
		DrawText(buffer, 10, 30, 20, GREEN);
		sprintf(buffer, "USED RAM: %.2fGB/%.2fGB", (float)used/1000000000.0, (float)total/1000000000.0);
		DrawText(buffer, 10, 50, 20, GREEN);
		EndDrawing();
	}


	//remove the cpu thread
	pthread_cancel(cpu_thread);
	pthread_mutex_destroy(&cpu_mutex);

	CloseWindow();

	return 0;
}