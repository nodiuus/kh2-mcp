#include "util.hpp"

#include <Windows.h>
#include <cstdio>

namespace utils {
	void create_console(const char* name) {
		AllocConsole();
		SetConsoleTitleA(name);
		freopen("CONOUT$", "w", stdout);
		freopen("CONIN$", "r", stdin);
	}
};