#pragma once

#include <mcp/server/McpServer.hpp>
#include <mcp/transport/StdioServerTransport.hpp>

namespace tools {
	mcp::CallToolResult echo_tool(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
	mcp::CallToolResult test_tool(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx);
};