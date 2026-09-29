#include "tools.hpp"

#include <iostream>

namespace tools {
	mcp::CallToolResult echo_tool(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx) {
		auto& params = ctx.Params();

		std::string text;

		if (params.arguments && params.arguments->Contains("text")) {
			text = (*params.arguments)["text"].GetString();
		}

		mcp::CallToolResult result;
		result.content.push_back(mcp::TextContent{ "text", text });

		return result;
	}

	mcp::CallToolResult test_tool(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx) {
		mcp::CallToolResult result;

		result.content.push_back(mcp::TextContent{ "text", "tool calls work" });

		return result;
	}
};
