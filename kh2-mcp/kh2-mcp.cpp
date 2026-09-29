// kh2-mcp.cpp : Defines the entry point for the application.
//

#include <mcp/server/McpServer.hpp>
#include <mcp/transport/StreamableHttpServerTransport.hpp>
#include <mcp/transport/StdioServerTransport.hpp>
#include <mcp/log.hpp>

#include "kh2-mcp.h"
#include "tools.hpp"

using namespace mcp;

void logger(const LogRecord& r) {
	std::cout << "[" << static_cast<int>(r.level) << "] " << " " << r.tag << " " << r.message << std::endl;
}

int main() {
    StreamableHttpServerOptions http_opts;
    http_opts.port = 3001;
    http_opts.stateless = true;

    auto transport = std::make_shared<StreamableHttpServerTransport>(http_opts);

    SetLogLevel(LogLevel::Info);
    SetLogHandler(logger);

    ServerOptions opts;
    opts.server_info = Implementation{ "MyServer", "1.0.0" };
    opts.declare_logging = true;
    opts.cache_hints = std::map<std::string, CacheHint, std::less<>>{
    { "tools/list", CacheHint{ 60000, "private" } },
    };
    opts.on_client_connected = [&](const mcp::Implementation &client_info) {
        std::cout << "client: " << client_info.name << std::endl;
    };
    opts.on_transport_close = [&]() {
        std::cout << "transport closed" << std::endl;
    };

    std::cout << "[+] mcp server started\n";

    auto server = McpServer::Create(std::move(transport), opts);

    server->RegisterTool("echo", ToolOptions{}.Description("Echo input text back"), tools::echo_tool);
    server->RegisterTool("test", ToolOptions{}.Description("just a test :)"), tools::test_tool);

    server->Run();
    return 0;
}