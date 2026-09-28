// kh2-mcp.cpp : Defines the entry point for the application.
//

#include <mcp/server/McpServer.hpp>
#include <mcp/transport/StdioServerTransport.hpp>

#include "kh2-mcp.h"
#include "tools.hpp"

using namespace mcp;

int main() {
    auto transport = std::make_shared<StdioServerTransport>();

    ServerOptions opts;
    opts.server_info = Implementation{ "MyServer", "1.0.0" };
    opts.declare_logging = true;
    opts.cache_hints = std::map<std::string, CacheHint, std::less<>>{
    { "tools/list", CacheHint{ 60000, "private" } },
    };
    opts.on_client_connected = [&](const mcp::Implementation &client_info) {
        std::cerr << "client: " << client_info.name << std::endl;
    };

    auto server = McpServer::Create(std::move(transport), opts);

    server->RegisterTool("echo", ToolOptions{}.Description("Echo input text back"), tools::echo_tool);

    server->Run();
    return 0;
}