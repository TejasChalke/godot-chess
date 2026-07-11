#ifndef GODOT_BOT_H
#define GODOT_BOT_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/string.hpp>

#include "engine/bot.h"

using namespace godot;

class GodotBot : public RefCounted {
    GDCLASS(GodotBot, RefCounted);

private:
    Bot* bot;

protected:
    static void _bind_methods();

public:
    GodotBot();
    ~GodotBot();

    void setup(String fen, int search_time_in_millis);

    Array get_legal_moves();
    bool play_move(String move);
    String get_bot_move();
};

#endif