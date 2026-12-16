#include "xac/key_map.hpp"

namespace xac {
namespace {

struct Slice {
    const char* p;
    size_t n;
};

bool IsSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

void Trim(Slice* s) {
    while (s->n && IsSpace(s->p[0])) {
        ++s->p;
        --s->n;
    }
    while (s->n && IsSpace(s->p[s->n - 1])) --s->n;
}

char Lower(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }

bool EqualsIgnoreCase(Slice s, const char* literal) {
    size_t i = 0;
    for (; i < s.n && literal[i] != '\0'; ++i) {
        if (Lower(s.p[i]) != Lower(literal[i])) return false;
    }
    return i == s.n && literal[i] == '\0';
}

bool StartsWithIgnoreCase(Slice s, const char* prefix) {
    size_t i = 0;
    for (; prefix[i] != '\0'; ++i) {
        if (i >= s.n || Lower(s.p[i]) != Lower(prefix[i])) return false;
    }
    return true;
}

bool ActionFromName(Slice s, KeyAction* out) {
    static const struct {
        const char* name;
        KeyAction action;
    } names[] = {
        {"mirror", KeyAction::Mirror},
        {"native", KeyAction::Mirror},
        {"jump", KeyAction::Jump},
        {"run", KeyAction::Run},
        {"attack", KeyAction::Attack},
        {"confirm", KeyAction::Confirm},
        {"cancel", KeyAction::Cancel},
        {"none", KeyAction::None},
        {"off", KeyAction::None},
        {"switch_a", KeyAction::SwitchA},
        {"switch_b", KeyAction::SwitchB},
        {"switch_x", KeyAction::SwitchX},
        {"switch_y", KeyAction::SwitchY},
    };
    for (const auto& name : names) {
        if (EqualsIgnoreCase(s, name.name)) {
            *out = name.action;
            return true;
        }
    }
    return false;
}

bool FaceFromName(Slice s, int* out) {
    if (s.n != 1) return false;
    switch (Lower(s.p[0])) {
        case 'a': *out = 0; return true;
        case 'b': *out = 1; return true;
        case 'x': *out = 2; return true;
        case 'y': *out = 3; return true;
        default: return false;
    }
}

}  // namespace

KeyMap DefaultKeyMap() {
    KeyMap map{};
    const KeyAction gameplay[4] = {KeyAction::Jump, KeyAction::Mirror, KeyAction::Mirror, KeyAction::Mirror};
    const KeyAction menu[4] = {KeyAction::Confirm, KeyAction::Mirror, KeyAction::Mirror, KeyAction::Mirror};
    for (int i = 0; i < 4; ++i) {
        map.gameplay[i] = gameplay[i];
        map.menu[i] = menu[i];
    }
    return map;
}

bool ParseKeyMap(const char* text, size_t size, KeyMap* out) {
    KeyMap map = DefaultKeyMap();
    if (!out || (!text && size)) return false;
    bool ok = true;
    int section = -1;  // 0 gameplay, 1 menu
    size_t pos = 0;
    while (pos < size) {
        size_t end = pos;
        while (end < size && text[end] != '\n') ++end;
        Slice line{text + pos, end - pos};
        pos = end < size ? end + 1 : end;

        // Strip a comment and surrounding whitespace.
        for (size_t i = 0; i < line.n; ++i) {
            if (line.p[i] == '#' || line.p[i] == ';') {
                line.n = i;
                break;
            }
        }
        Trim(&line);
        if (line.n == 0) continue;

        if (line.p[0] == '[') {
            size_t close = 1;
            while (close < line.n && line.p[close] != ']') ++close;
            if (close == line.n) {
                ok = false;
                continue;
            }
            Slice name{line.p + 1, close - 1};
            Trim(&name);
            if (EqualsIgnoreCase(name, "gameplay")) {
                section = 0;
            } else if (EqualsIgnoreCase(name, "menu")) {
                section = 1;
            } else {
                ok = false;
            }
            continue;
        }

        size_t eq = 0;
        while (eq < line.n && line.p[eq] != '=') ++eq;
        if (eq == line.n) {
            ok = false;
            continue;
        }
        Slice key{line.p, eq};
        Slice value{line.p + eq + 1, line.n - eq - 1};
        Trim(&key);
        Trim(&value);
        if (key.n == 0 || value.n == 0) {
            ok = false;
            continue;
        }

        int context = section;
        Slice face_name = key;
        if (StartsWithIgnoreCase(key, "gameplay_")) {
            context = 0;
            face_name = {key.p + 9, key.n - 9};
        } else if (StartsWithIgnoreCase(key, "menu_")) {
            context = 1;
            face_name = {key.p + 5, key.n - 5};
        }
        Trim(&face_name);
        int face = 0;
        KeyAction action = KeyAction::Mirror;
        if (context < 0 || !FaceFromName(face_name, &face) || !ActionFromName(value, &action)) {
            ok = false;
            continue;
        }
        if (context == 0) {
            map.gameplay[face] = action;
        } else {
            map.menu[face] = action;
        }
    }
    *out = map;
    return ok;
}

}  // namespace xac
