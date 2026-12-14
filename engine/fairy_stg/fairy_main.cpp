#include "fairy_stg.h"

int main(int, char**)
{
	auto& stg = fairy::FairySTG::instance();

	if (!stg.init()) {
		return -1;
	}
	
	stg.SetTitle("清纯伪娘吕建强");
	stg.SetWindowSize(1280, 720);
	stg.SetWindowed(true); 
	stg.SetResizable(true);

	return stg.run();
}
