#pragma once

#include <cstdint>
#include <Windows.h>

#define KH2_BASE reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))
#define KH2_REBASE(rva) (KH2_BASE + static_cast<std::uintptr_t>(rva))

namespace kh2 {
    struct vec4 {
        float x;
        float y;
        float z;
        float w;
    };

    struct hp_slot {
        int32_t current; // +0x00
        int32_t max;     // +0x04
        int32_t min;     // +0x08
    };

    struct stats {
        hp_slot hp[32];          // +0x000
        int32_t mp_current;      // +0x180
        int32_t mp_max;          // +0x184
    };

    struct actor {
        char pad_0000[0x10];
        vec4 move_vector;        // +0x010
        char pad_0020[0x5A0];
        stats* battle_stats;     // +0x5C0
        char pad_05C8[0x1E0];
        float facing_yaw;        // +0x7A8
    };

    namespace rva {
        constexpr std::uintptr_t resolve_handle = 0x4AD270;
        constexpr std::uintptr_t get_current_actor = 0x3B3E80;
        constexpr std::uintptr_t status_adjust_hp = 0x3C0860;
        constexpr std::uintptr_t status_adjust_mp = 0x3C0890;
		constexpr std::uintptr_t select_and_start_attack = 0x3A8690;
        constexpr std::uintptr_t start_attack = 0x3D78D0;
        constexpr std::uintptr_t set_move_vector_and_speed = 0x3B9DA0;
        constexpr std::uintptr_t set_facing_yaw_from_vector = 0x3B65C0;
    }

    namespace fn {
        using resolve_handle_t = void* (__fastcall*)(uint32_t handle);
        using get_current_actor_t = actor * (__fastcall*)();
        using status_adjust_hp_t = int64_t(__fastcall*)(stats* s, int delta, int slot);
        using status_adjust_mp_t = int64_t(__fastcall*)(stats* s, int delta);
		using select_and_start_attack_t = int64_t(__fastcall*)(actor* a);
        using start_attack_t = int64_t(__fastcall*)(actor* a, std::uintptr_t attack_record, std::uintptr_t target_ref);
        using set_move_vector_and_speed_t = void(__fastcall*)(actor* a, vec4* direction, float speed);
        using set_facing_yaw_from_vector_t = void(__fastcall*)(actor* a, float* direction);
        using apply_movement_impulse_t = void(__fastcall*)(void* movement_controller, actor* a, vec4* movement);

        inline auto resolve_handle =
            reinterpret_cast<resolve_handle_t>(KH2_REBASE(rva::resolve_handle));

        inline auto get_current_actor =
            reinterpret_cast<get_current_actor_t>(KH2_REBASE(rva::get_current_actor));

        inline auto status_adjust_hp =
            reinterpret_cast<status_adjust_hp_t>(KH2_REBASE(rva::status_adjust_hp));

        inline auto status_adjust_mp =
            reinterpret_cast<status_adjust_mp_t>(KH2_REBASE(rva::status_adjust_mp));

		inline auto select_and_start_attack = 
            reinterpret_cast<select_and_start_attack_t>(KH2_REBASE(rva::select_and_start_attack));

        inline auto start_attack =
            reinterpret_cast<start_attack_t>(KH2_REBASE(rva::start_attack));

        inline auto set_move_vector_and_speed =
            reinterpret_cast<set_move_vector_and_speed_t>(KH2_REBASE(rva::set_move_vector_and_speed));

        inline auto set_facing_yaw_from_vector =
            reinterpret_cast<set_facing_yaw_from_vector_t>(KH2_REBASE(rva::set_facing_yaw_from_vector));
    }
}
