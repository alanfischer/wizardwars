// Made by lite-godot's tools/gdsub.py from src/brains/relay_brain.gd, whose host is src/brains/relay_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// A multi_manager, trigger_relay or trigger_auto: when it passes a trigger on, and when it takes another. One copy
// for every build: Godot runs this (src/entities/multi_manager.gd, trigger_relay.gd), and the native builds its C++
// (native/wizardwars/relay_gen.h, made by extern/lite-godot/tools/gdsub.py). Seconds.
#pragma once
#include <stdint.h>

namespace relay {

template <typename Host> struct RelayBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	bool threaded = false; // each trigger runs its own copy of the sequence: a relay's, or by SF_MULTIMAN_THREAD
	bool running = false;

	// CMultiManager::ManagerUse clears its Use until the last target has fired, so a manager without the thread flag
	// ignores triggers while its sequence is still running.
	void set_off() {
		if (running) {
			return;
		}
		running = !threaded;
		int32_t many = this->outputs();
		for (int32_t i = 0, i_end = many; i < i_end; ++i) {
			if (this->delay_of(i) > Host::lit(0.0)) {
				this->fire_later(i, this->delay_of(i));
			} else {
				this->fire(i);
			}
		}
		if (many == 0 || this->delay_of(many - 1) <= Host::lit(0.0)) {
			running = false;
		}
	}

	// The time of one of them has come. It takes no trigger till the last has fired, that one's own included.
	void due(int32_t output) {
		this->fire(output);
		if (output == this->outputs() - 1) {
			running = false;
		}
	}
};

// The host, as src/brains/relay_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	int32_t outputs() { return body->outputs(); }
	real delay_of(int32_t output) { return body->delay_of(output); }
	void fire(int32_t output) { body->fire(output); }
	void fire_later(int32_t output, real seconds) { body->fire_later(output, seconds); }
};

// The script on a body: RelayBrain<host<Body>>.
template <typename Body> using brain = RelayBrain<host<Body>>;

} // namespace relay
