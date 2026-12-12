#include "fairy_stg.h"

int main(int, char**)
{
	fairy::FairySTG stg;
	
	stg.SetTitle("清纯伪娘吕建强在经历乳房高潮后恶堕成肉便器");
	stg.SetWindowSize(1280, 720);
	stg.SetWindowed(true); 
	stg.SetResizable(true);
	stg.SetResolution(1280, 960);
	stg.SetClearColor({ 255,60,0,200 });

	return stg.run();
}
