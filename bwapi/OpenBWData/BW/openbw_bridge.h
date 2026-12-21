#pragma once

#include <hce/module.hpp>
#include <hce/channel.hpp>
#include <string>
#include <filesystem>
#include <variant>
#include <stdexcept>

#include "openbw_module.h"

namespace bw {

struct openbw_bridge {
	hce::chan<bwgame::command> cmd;
	hce::chan<bwgame::event> evt;
	bwgame::openbw_module_context ctx{};
	hce::awt<int> running;

	// Owned storage so ctx pointers stay valid for the module's lifetime.
	std::string data_path_;
	std::string map_path_;
	std::string so_path_;

	openbw_bridge() {
		cmd = hce::chan<bwgame::command>::make(1024);
		evt = hce::chan<bwgame::event>::make(1024);
	}

	~openbw_bridge() {
		// If the module is still running, ask it to stop and let the
		// awaitable destructor block until it exits.
		if (running.valid()) {
			auto awt = hce::schedule(stop());
			(void)awt;
		}
	}

	void start(const std::string& so_path,
	           const std::string& data_path,
	           const std::string& map_path = {}) {
		so_path_ = so_path;
		data_path_ = data_path;
		map_path_ = map_path;
		ctx.data_path = data_path_.c_str();
		ctx.map_path = map_path_.empty() ? nullptr : map_path_.c_str();
		ctx.cmd = cmd;
		ctx.evt = evt;
		running = hce::module::import(so_path_, &ctx);
	}

	hce::co<void> next_frame() {
		co_await cmd.send(bwgame::cmd_next_frame{});
		bwgame::event e;
		co_await evt.recv(e);
		if (!std::holds_alternative<bwgame::evt_frame_done>(e)) {
			throw std::runtime_error("openbw_bridge: expected evt_frame_done");
		}
	}

	hce::co<void> load_map(const std::string& path, bool initial = true) {
		co_await cmd.send(bwgame::cmd_load_map{path, initial});
		bwgame::event e;
		co_await evt.recv(e);
		if (!std::holds_alternative<bwgame::evt_map_loaded>(e)) {
			throw std::runtime_error("openbw_bridge: expected evt_map_loaded");
		}
	}

	hce::co<void> stop() {
		co_await cmd.send(bwgame::cmd_stop{});
		bwgame::event e;
		co_await evt.recv(e);
		co_await std::move(running);
	}
};

} // namespace bw
