// kh2-mcp.cpp : Defines the entry point for the application.
//

#include <mcp/server/McpServer.hpp>
#include <mcp/transport/StreamableHttpServerTransport.hpp>
#include <mcp/transport/StdioServerTransport.hpp>
#include <mcp/log.hpp>

#include <Windows.h>

#include "kh2-mcp.h"
#include "tools.hpp"
#include "util.hpp"

using namespace mcp;

void entry() {
    utils::create_console("kh2-mcp");

    StreamableHttpServerOptions http_opts;
    http_opts.port = 3001;
    http_opts.stateless = true;

    auto transport = std::make_shared<StreamableHttpServerTransport>(http_opts);

    ServerOptions opts;
    opts.server_info = Implementation{ "MyServer", "1.0.0" };
    opts.declare_logging = true;
    opts.cache_hints = std::map<std::string, CacheHint, std::less<>>{
    { "tools/list", CacheHint{ 60000, "private" } },
    };
    opts.on_client_connected = [&](const mcp::Implementation& client_info) {
        std::cout << "client: " << client_info.name << std::endl;
        };
    opts.on_transport_close = [&]() {
        std::cout << "transport closed" << std::endl;
        };

    std::cout << "[+] mcp server started\n";

    auto server = McpServer::Create(std::move(transport), opts);

    server->RegisterTool("echo", ToolOptions{}.Description("Echo input text back"), tools::echo_tool);
    server->RegisterTool("test", ToolOptions{}.Description("just a test :)"), tools::test_tool);
    server->RegisterTool("simulate_keypress", ToolOptions{}.Description("Simulate multiple key presses"), tools::simulate_keypress); 
    server->RegisterTool("move_actor", ToolOptions{}.Description("Move the current actor using WASD-style movement vectors"), tools::move_actor);
    server->RegisterTool("movement", ToolOptions{}.Description("Alias for move_actor"), tools::move_actor);
    server->RegisterTool("modify_stats", ToolOptions{}.Description("Modify actor stats"), tools::modify_stats);
    server->RegisterTool("start_attack", ToolOptions{}.Description("Start a battle attack"), tools::start_attack);

    server->Run();
}

DWORD WINAPI ServerThread() {
    entry(); // start MCP server here, outside loader lock
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)ServerThread, hModule, 0, nullptr);
    }
    return TRUE;
}
