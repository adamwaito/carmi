#include "hal_sim/sim_keys.h"

#include <SDL2/SDL.h>

namespace carmi::sim {

namespace {

using ui::InputEvent;
using ui::Key;

struct Mapping {
  SDL_Keycode code;
  Key key;
};

const Mapping kKeys[] = {
    // Mockup shortcuts.
    {SDLK_UP, Key::Up},
    {SDLK_DOWN, Key::Down},
    {SDLK_LEFT, Key::Left},
    {SDLK_RIGHT, Key::Right},
    {SDLK_RETURN, Key::Ok},
    {SDLK_KP_ENTER, Key::Ok},
    {SDLK_BACKSPACE, Key::Back},
    {SDLK_ESCAPE, Key::Back},
    {SDLK_TAB, Key::Page},
    {SDLK_SPACE, Key::Play},
    {SDLK_m, Key::Mode},
    {SDLK_h, Key::Hold},
    {SDLK_n, Key::Menu},
    {SDLK_LSHIFT, Key::Shift},
    {SDLK_RSHIFT, Key::Shift},
    // Macropad: F13-F24 in grid order.
    {SDLK_F13, Key::Mode},
    {SDLK_F14, Key::Hold},
    {SDLK_F15, Key::Play},
    {SDLK_F16, Key::Shift},
    {SDLK_F17, Key::Back},
    {SDLK_F18, Key::Up},
    {SDLK_F19, Key::Ok},
    {SDLK_F20, Key::Page},
    {SDLK_F21, Key::Left},
    {SDLK_F22, Key::Down},
    {SDLK_F23, Key::Right},
    {SDLK_F24, Key::Menu},
};

int SDLCALL watch(void* user, SDL_Event* ev) {
  auto* keys = static_cast<SimKeys*>(user);
  switch (ev->type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP: {
      const bool down = ev->type == SDL_KEYDOWN;
      const SDL_Keycode code = ev->key.keysym.sym;
      // Encoder.
      if (code == SDLK_LEFTBRACKET || code == SDLK_RIGHTBRACKET) {
        if (down) keys->push(InputEvent::turn(code == SDLK_RIGHTBRACKET ? 1 : -1));
        return 1;
      }
      if (code == SDLK_SLASH) {
        if (!ev->key.repeat) keys->push(down ? InputEvent::encoderDown() : InputEvent::encoderUp());
        return 1;
      }
      for (const Mapping& m : kKeys) {
        if (m.code != code) continue;
        keys->push(down ? InputEvent::down(m.key, ev->key.repeat != 0) : InputEvent::up(m.key));
        break;
      }
      return 1;
    }
    case SDL_MOUSEWHEEL: {
      int d = ev->wheel.y;
      if (ev->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) d = -d;
      if (d) keys->push(InputEvent::turn(d > 0 ? 1 : -1));
      return 1;
    }
    default:
      return 1;
  }
}

}  // namespace

void SimKeys::install() { SDL_AddEventWatch(watch, this); }

}  // namespace carmi::sim
