#include "application.hpp"

int main() {
	Application app;

	if (app.initialize()) {
		app.run();
	}

	app.shutdown();
}
