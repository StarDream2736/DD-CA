#include "monitor.h"
#include "web-worker.h"

int main(int argc, char *argv[]) {
	if (argc == 2 && strcmp(argv[1], "--web-worker") == 0) {
		return web_worker();
	}
	init_monitor(argc, argv);
	restart();
	ui_mainloop();
	close_monitor();
	return 0;
}
