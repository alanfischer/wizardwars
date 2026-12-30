// Made by lite-godot's tools/gdsub.py from src/brains/bolt_brain.gd, whose host is src/brains/bolt_brain_host.gd: edit
// those, not this. gdsub.py --check says whether it is up to date.
//
// What the spells that fly straight and hurt what they hit are: the magic missile (the plain one, the pair Life
// throws and Death's poisoned one), the mind missile, the ice poke's shards and the thornplant's spores. One copy for every build: Godot runs this
// (src/projectiles/bolt.gd), and the native builds its C++ (native/wizardwars/bolt_gen.h, made by
// extern/lite-godot/tools/gdsub.py). Metres and seconds.
#pragma once
#include <stdint.h>

namespace bolt {

enum Kind : uint8_t {
	MAGIC = 0,
	MIND = 1,
	SHARD = 2,
	SPORE = 3,
};
constexpr int Kind_size = 4;
constexpr const char * Kind_names[] = { "MAGIC", "MIND", "SHARD", "SPORE" };

constexpr int32_t SHARDS = 6; // a cast's, in a ring

template <typename Host> struct BoltBrain : Host {
	using real = typename Host::real;
	using Host::Host;

	static constexpr real MAGIC_COOLDOWN = Host::lit(0.6);
	static constexpr real PAIR_COOLDOWN = Host::lit(0.3); // one from each hand in turn
	static constexpr real MAGIC_MANA = Host::lit(5.0);
	static constexpr real MAGIC_SPEED = Host::lit(50.0); // 2000 GS * 0.025
	static constexpr real MAGIC_DAMAGE = Host::lit(15.0);
	static constexpr real MIND_COOLDOWN = Host::lit(1.2);
	static constexpr real MIND_MANA = Host::lit(10.0);
	static constexpr real MIND_SPEED = Host::lit(40.0);
	static constexpr real MIND_DAMAGE = Host::lit(30.0);
	static constexpr real SHARD_COOLDOWN = Host::lit(0.9);
	static constexpr real SHARD_MANA = Host::lit(5.0);
	static constexpr real SHARD_SPEED = Host::lit(25.0); // 1000 GS * 0.025
	static constexpr real SHARD_DAMAGE = Host::lit(10.0);
	static constexpr real SHARD_RING = Host::lit(0.4); // its radius
	static constexpr real SPORE_SPEED = Host::lit(20.0); // 800 GS * 0.025
	static constexpr real SPORE_DAMAGE = Host::lit(12.0);
	static constexpr real LIFETIME = Host::lit(5.0);
	static constexpr real CONTACT = Host::lit(0.5); // this near its path is hit
	static constexpr real SIDE = Host::lit(0.3); // a missile leaves this far to a side of the aim: the left, like the original (vOrigin - v_right * 8)

	Kind kind = Kind::MAGIC;
	bool flying = true;
	real age = Host::lit(0.0);

	real speed() {
		switch (kind) {
		case Kind::MIND: {
			return MIND_SPEED;
			break;
		}
		case Kind::SHARD: {
			return SHARD_SPEED;
			break;
		}
		case Kind::SPORE: {
			return SPORE_SPEED;
			break;
		}
		default: {
			return MAGIC_SPEED;
			break;
		}
		}
	}

	real damage() {
		switch (kind) {
		case Kind::MIND: {
			return MIND_DAMAGE;
			break;
		}
		case Kind::SHARD: {
			return SHARD_DAMAGE;
			break;
		}
		case Kind::SPORE: {
			return SPORE_DAMAGE;
			break;
		}
		default: {
			return MAGIC_DAMAGE;
			break;
		}
		}
	}

	void think(real dt) {
		if (!flying) {
			return;
		}
		age += dt;
		if (age >= LIFETIME) {
			flying = false;
			if (kind == Kind::SHARD) { // it shatters all the same
				this->show_hit();
			}
			this->gone();
		} else if (this->fly(dt)) {
			hit();
		}
	}

	// It met something, and is there now. The mind missile also rocks whoever it hits, and presses what it hits, so its casters
	// work a button or a door from across a room (proj_mindmissle, projectiles.cpp).
	void hit() {
		flying = false;
		this->strike(damage());
		if (kind == Kind::MIND) {
			this->rock();
			this->press();
		}
		this->show_hit();
		this->gone();
	}
};

// The host, as src/brains/bolt_brain_host.gd: each function hands on to the body
// by the same name. The script's floats are thousandths here: metres as millimetres,
// seconds as milliseconds.
template <typename Body> struct host {
	using real = int32_t;
	static constexpr real lit(double v) { return static_cast<real>(v * 1000 + (v < 0 ? -0.5 : 0.5)); }

	Body * body = nullptr;

protected:
	bool fly(real dt) { return body->fly(dt); }
	void strike(real damage) { body->strike(damage); }
	void rock() { body->rock(); }
	void press() { body->press(); }
	void show_hit() { body->show_hit(); }
	void gone() { body->gone(); }
};

// The script on a body: BoltBrain<host<Body>>.
template <typename Body> using brain = BoltBrain<host<Body>>;

} // namespace bolt
