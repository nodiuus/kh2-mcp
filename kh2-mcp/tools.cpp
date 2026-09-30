#include "tools.hpp"
#include "kh2.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <Windows.h>

#undef min
#undef max

namespace {
	std::string to_lower(std::string value) {
		std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});

		return value;
	}

	WORD virtual_key_from_name(const std::string& key) {
		if (key.empty()) {
			return 0;
		}

		std::string normalized = to_lower(key);

		if (normalized.size() == 1) {
			unsigned char c = static_cast<unsigned char>(normalized[0]);

			if (std::isalpha(c)) {
				return static_cast<WORD>(std::toupper(c));
			}

			if (std::isdigit(c)) {
				return static_cast<WORD>(c);
			}

			SHORT vk_scan = VkKeyScanA(static_cast<char>(c));
			return vk_scan == -1 ? 0 : static_cast<WORD>(LOBYTE(vk_scan));
		}

		if (normalized == "space") return VK_SPACE;
		if (normalized == "enter" || normalized == "return") return VK_RETURN;
		if (normalized == "tab") return VK_TAB;
		if (normalized == "escape" || normalized == "esc") return VK_ESCAPE;
		if (normalized == "shift") return VK_SHIFT;
		if (normalized == "ctrl" || normalized == "control") return VK_CONTROL;
		if (normalized == "alt") return VK_MENU;
		if (normalized == "up") return VK_UP;
		if (normalized == "down") return VK_DOWN;
		if (normalized == "left") return VK_LEFT;
		if (normalized == "right") return VK_RIGHT;

		return 0;
	}

	bool send_key_event(WORD vk, bool is_down) {
		INPUT input = {};
		input.type = INPUT_KEYBOARD;
		input.ki.wVk = vk;
		input.ki.dwFlags = is_down ? 0 : KEYEVENTF_KEYUP;

		return SendInput(1, &input, sizeof(INPUT)) == 1;
	}

	float get_float_arg(const mcp::JsonValue& args, const char* name, float default_value) {
		if (!args.Contains(name)) {
			return default_value;
		}

		const auto& value = args[name];

		if (value.IsInt()) {
			return static_cast<float>(value.GetInt());
		}

		if (value.IsDouble()) {
			return static_cast<float>(value.GetDouble());
		}

		return default_value;
	}

	int get_int_arg(const mcp::JsonValue& args, const char* name, int default_value) {
		if (!args.Contains(name)) {
			return default_value;
		}

		const auto& value = args[name];

		if (value.IsInt()) {
			return static_cast<int>(value.GetInt());
		}

		if (value.IsDouble()) {
			return static_cast<int>(value.GetDouble());
		}

		return default_value;
	}

	void push_key_name(std::vector<std::string>& keys, const mcp::JsonValue& key) {
		if (key.IsString()) {
			keys.push_back(key.GetString());
		}
	}

	std::vector<std::vector<std::string>> parse_movement_sequence(const mcp::JsonValue& args) {
		std::vector<std::vector<std::string>> sequence;

		if (args.Contains("sequence")) {
			const auto& sequence_arg = args["sequence"];

			if (sequence_arg.IsArray()) {
				for (const auto& step_arg : sequence_arg.GetArray()) {
					std::vector<std::string> step;

					if (step_arg.IsArray()) {
						for (const auto& key_arg : step_arg.GetArray()) {
							push_key_name(step, key_arg);
						}
					}
					else {
						push_key_name(step, step_arg);
					}

					if (!step.empty()) {
						sequence.push_back(step);
					}
				}
			}
		}

		if (sequence.empty() && args.Contains("keys")) {
			const auto& keys_arg = args["keys"];
			std::vector<std::string> step;

			if (keys_arg.IsArray()) {
				for (const auto& key_arg : keys_arg.GetArray()) {
					push_key_name(step, key_arg);
				}
			}
			else {
				push_key_name(step, keys_arg);
			}

			if (!step.empty()) {
				sequence.push_back(step);
			}
		}

		return sequence;
	}

	kh2::vec4 movement_vector_from_keys(kh2::actor* actor, const std::vector<std::string>& keys) {
		const float yaw = actor != nullptr ? actor->facing_yaw : 0.0f;
		const float forward_x = static_cast<float>(std::sin(yaw));
		const float forward_z = static_cast<float>(std::cos(yaw));
		const float right_x = static_cast<float>(std::cos(yaw));
		const float right_z = -static_cast<float>(std::sin(yaw));

		kh2::vec4 direction{ 0.0f, 0.0f, 0.0f, 1.0f };

		for (const auto& key : keys) {
			const std::string normalized = to_lower(key);

			if (normalized == "w" || normalized == "forward" || normalized == "up") {
				direction.x += forward_x;
				direction.z += forward_z;
			}
			else if (normalized == "s" || normalized == "back" || normalized == "backward" || normalized == "down") {
				direction.x -= forward_x;
				direction.z -= forward_z;
			}
			else if (normalized == "d" || normalized == "right") {
				direction.x += right_x;
				direction.z += right_z;
			}
			else if (normalized == "a" || normalized == "left") {
				direction.x -= right_x;
				direction.z -= right_z;
			}
		}

		const float length = std::sqrt((direction.x * direction.x) + (direction.z * direction.z));

		if (length > 0.0001f) {
			direction.x /= length;
			direction.z /= length;
		}

		return direction;
	}

	bool has_movement(const kh2::vec4& direction) {
		return std::fabs(direction.x) > 0.0001f || std::fabs(direction.z) > 0.0001f;
	}

	void clear_actor_movement(kh2::actor* actor) {
		if (actor == nullptr) {
			return;
		}

		actor->move_vector = kh2::vec4{ 0.0f, 0.0f, 0.0f, 0.0f };
	}

	void apply_actor_displacement(kh2::actor* actor, kh2::vec4& movement) {
		if (actor == nullptr) {
			return;
		}

		const auto actor_address = reinterpret_cast<std::uintptr_t>(actor);
		const uint32_t movement_controller_handle = *reinterpret_cast<uint32_t*>(actor_address + 0x0C);
		void* movement_controller = kh2::fn::resolve_handle(movement_controller_handle);

		if (movement_controller == nullptr) {
			return;
		}

		auto vtable = *reinterpret_cast<void***>(movement_controller);
		auto apply_movement_impulse =
			reinterpret_cast<kh2::fn::apply_movement_impulse_t>(vtable[3]);

		apply_movement_impulse(movement_controller, actor, &movement);
	}

	void apply_actor_movement(kh2::actor* actor, kh2::vec4& direction, float speed) {
		if (actor == nullptr || !has_movement(direction)) {
			clear_actor_movement(actor);
			return;
		}

		kh2::fn::set_move_vector_and_speed(actor, &direction, speed);
		kh2::fn::set_facing_yaw_from_vector(actor, &direction.x);

		kh2::vec4 displacement = direction;
		displacement.y = 0.0f;
		displacement.w = speed;

		apply_actor_displacement(actor, displacement);
	}
}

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
	
	mcp::CallToolResult simulate_keypress(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx) {
		auto& params = ctx.Params();
		
		std::vector<std::string> keys;

		if (params.arguments && params.arguments->Contains("keys")) {
			const auto& keys_arg = (*params.arguments)["keys"];

			if (keys_arg.IsArray()) {
				for (const auto& key : keys_arg.GetArray()) {
					if (key.IsString()) {
						keys.push_back(key.GetString());
					}
				}
			}
			else if (keys_arg.IsString()) {
				std::stringstream keys_stream(keys_arg.GetString());
				std::string buffer;

				while (keys_stream >> buffer) {
					keys.push_back(buffer);
				}
			}
		}

		int hold_ms = 80;
		int gap_ms = 30;
		int repeat = 1;

		if (params.arguments && params.arguments->Contains("hold_ms")) {
			hold_ms = static_cast<int>((*params.arguments)["hold_ms"].GetInt());
		}

		mcp::CallToolResult result;

		if (params.arguments && params.arguments->Contains("gap_ms")) {
			gap_ms = static_cast<int>((*params.arguments)["gap_ms"].GetInt());
		}

		if (params.arguments && params.arguments->Contains("repeat")) {
			repeat = static_cast<int>((*params.arguments)["repeat"].GetInt());
		}

		hold_ms = std::clamp(hold_ms, 1, 5000);
		gap_ms = std::clamp(gap_ms, 0, 5000);
		repeat = std::clamp(repeat, 1, 100);

		if (keys.empty()) {
			result.content.push_back(mcp::TextContent{ "text", "No keys provided. Use keys as an array, like [\"W\", \"A\", \"S\", \"D\"]" });
			return result;
		}

		int presses_sent = 0;

		for (int i = 0; i < repeat; ++i) {
			for (const std::string& key : keys) {
				WORD vk = virtual_key_from_name(key);

				if (vk == 0) {
					result.content.push_back(mcp::TextContent{ "text", "Unknown key: " + key });
					return result;
				}

				if (!send_key_event(vk, true)) {
					send_key_event(vk, false);
					result.content.push_back(mcp::TextContent{ "text", "Failed to press key: " + key });
					return result;
				}

				std::this_thread::sleep_for(std::chrono::milliseconds(hold_ms));

				if (!send_key_event(vk, false)) {
					result.content.push_back(mcp::TextContent{ "text", "Failed to release key: " + key });
					return result;
				}

				++presses_sent;

				if (gap_ms > 0) {
					std::this_thread::sleep_for(std::chrono::milliseconds(gap_ms));
				}
			}
		}

		result.content.push_back(mcp::TextContent{ "text", "Simulated " + std::to_string(presses_sent) + " key presses" });

		return result;
	}

	mcp::CallToolResult move_actor(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx) {
		auto& params = ctx.Params();

		mcp::CallToolResult result;

		if (!params.arguments) {
			result.content.push_back(mcp::TextContent{ "text", "No movement arguments provided. Use keys or sequence." });
			return result;
		}

		auto sequence = parse_movement_sequence(*params.arguments);

		if (sequence.empty()) {
			result.content.push_back(mcp::TextContent{ "text", "No movement keys provided. Example: {\"keys\":[\"W\"]} or {\"sequence\":[\"W\",\"D\",\"S\",\"A\"]}" });
			return result;
		}

		int hold_ms = get_int_arg(*params.arguments, "hold_ms", 250);
		int gap_ms = get_int_arg(*params.arguments, "gap_ms", 50);
		int repeat = get_int_arg(*params.arguments, "repeat", 1);
		float speed = get_float_arg(*params.arguments, "speed", 1.0f);

		hold_ms = std::clamp(hold_ms, 16, 5000);
		gap_ms = std::clamp(gap_ms, 0, 5000);
		repeat = std::clamp(repeat, 1, 100);
		speed = std::clamp(speed, 0.0f, 20.0f);

		kh2::actor* current_actor = kh2::fn::get_current_actor();

		if (current_actor == nullptr) {
			result.content.push_back(mcp::TextContent{ "text", "No current actor found" });
			return result;
		}

		int applied_steps = 0;
		constexpr int tick_ms = 16;

		for (int i = 0; i < repeat; ++i) {
			for (const auto& step : sequence) {
				kh2::vec4 direction = movement_vector_from_keys(current_actor, step);

				if (!has_movement(direction)) {
					result.content.push_back(mcp::TextContent{ "text", "Movement step had no recognized movement keys" });
					clear_actor_movement(current_actor);
					return result;
				}

				int elapsed_ms = 0;

				while (elapsed_ms < hold_ms) {
					current_actor = kh2::fn::get_current_actor();

					if (current_actor == nullptr) {
						result.content.push_back(mcp::TextContent{ "text", "Current actor disappeared during movement" });
						return result;
					}

					apply_actor_movement(current_actor, direction, speed);

					const int sleep_ms = std::min(tick_ms, hold_ms - elapsed_ms);
					std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
					elapsed_ms += sleep_ms;
				}

				clear_actor_movement(current_actor);
				++applied_steps;

				if (gap_ms > 0) {
					std::this_thread::sleep_for(std::chrono::milliseconds(gap_ms));
				}
			}
		}

		clear_actor_movement(current_actor);
		result.content.push_back(mcp::TextContent{ "text", "Applied " + std::to_string(applied_steps) + " movement steps" });

		return result;
	}

	mcp::CallToolResult modify_stats(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx) {
		auto& params = ctx.Params();

		mcp::CallToolResult result;
		if (params.arguments && params.arguments->Contains("health")) {
			int health_delta = (*params.arguments)["health"].GetInt();
			kh2::actor* current_actor = kh2::fn::get_current_actor();

			if (current_actor) {
				kh2::stats* battle_stats = current_actor->battle_stats;
				if (battle_stats) {
					kh2::fn::status_adjust_hp(battle_stats, health_delta, 0);
					result.content.push_back(mcp::TextContent{ "text", "Modified health by " + std::to_string(health_delta) });
					std::cout << "Modified health by " << health_delta << std::endl;
				}
			}
		}

		return result;
	}

	mcp::CallToolResult start_attack(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx) {
		auto& params = ctx.Params();

		mcp::CallToolResult result;

		kh2::actor* current_actor = kh2::fn::get_current_actor();

		if (current_actor) {
			kh2::fn::select_and_start_attack(current_actor);
			result.content.push_back(mcp::TextContent{ "text", "Started attack" });
			std::cout << "Started attack" << std::endl;
		} else {
			result.content.push_back(mcp::TextContent{ "text", "No current actor found" });
			std::cout << "No current actor found" << std::endl;
		}

		return result;
	}

	mcp::CallToolResult test_tool(const mcp::RequestContext<mcp::CallToolRequestParams>& ctx) {
		mcp::CallToolResult result;

		result.content.push_back(mcp::TextContent{ "text", "tool calls work" });

		return result;
	}
};
