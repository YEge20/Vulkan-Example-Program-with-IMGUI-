#include "Logger.h"
#include "Application.h"

int main(void)
{
    /* 初始化日志工具 */
    Logger::Init();

    Application app;
    try {
        app.run();
    }
    catch (std::exception e){
        LOG_ERROR("fatel error:{0}", e.what());
        return -2;
    }

    return 0;
}