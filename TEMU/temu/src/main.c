#include "monitor.h"

int main(int argc, char *argv[]) {
	init_monitor(argc, argv);
	restart();
	ui_mainloop();
	close_monitor();
	return 0;
}
