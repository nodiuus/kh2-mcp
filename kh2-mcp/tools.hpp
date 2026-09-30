#pragma once

#include <mcp/server/McpServer.hpp>
#include <mcp/transport/StdioServerTransport.hpp>

namespace tools {
	mcp::CallToolResult echo_tool(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
	mcp::CallToolResult simulate_keypress(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
	mcp::CallToolResult move_actor(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
	mcp::CallToolResult modify_stats(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
	mcp::CallToolResult start_attack(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
	mcp::CallToolResult test_tool(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
};
