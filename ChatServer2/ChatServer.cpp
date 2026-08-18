#include "LogicSystem.h"
#include <csignal>
#include <thread>
#include <mutex>
#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ConfigMgr.h"
#include <iostream>

bool bstop = false;
std::condition_variable cond_quit;
std::mutex mutex_quit;
int main()
{
    try {
        auto& cfg = ConfigMgr::Inst();
        auto pool = AsioIOServicePool::GetInstance();
        boost::asio::io_context io;
        boost::asio::signal_set signals(io, SIGINT, SIGTERM);
        signals.async_wait([&io, pool](auto, auto) {
            io.stop();
            pool->Stop();
            });
        auto port_str = cfg["SelfServer"]["Port"];
        CServer s(io, atoi(port_str.c_str()));
        io.run();
    }
    catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    }
}
