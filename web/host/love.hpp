// Compiled into the single-threaded love.js host. Events arrive between
// frames on the main Lua state, separate from LÖVE's suspended game coroutine.
#include "arcade.h"
static lua_State *arcade;

extern "C" EMSCRIPTEN_KEEPALIVE void webInput(int index, double value) {
    if (index == -1) SDL_ResetKeyboard();
    lua_getglobal(arcade, "webInput");
    lua_pushinteger(arcade, index);
    lua_pushnumber(arcade, value);
    if (lua_pcall(arcade, 2, 0, 0)) {
        fprintf(stderr, "%s\n", lua_tostring(arcade, -1));
        lua_pop(arcade, 1);
    }
}

static void bindArcade(lua_State *L) {
    // SDL maps beforeunload to an extra quit, even on a cancelled reload.
    // Only the game's explicit Save + Exit should rotate the backup on quit.
    SDL_EventState(SDL_APP_TERMINATING, SDL_DISABLE);
    arcade = L;
    lua_register(L, "webStatus", [](lua_State *state) {
        webStatus(lua_toboolean(state, 4) ? -1 : lua_toboolean(state, 1), lua_toboolean(state, 2), lua_toboolean(state, 3));
        return 0;
    });
    lua_register(L, "webLetter", [](lua_State *state) {
        lua_pushstring(state, webLabel(luaL_checkint(state, 1)));
        return 1;
    });
    lua_register(L, "webPad", [](lua_State *state) {
        lua_pushboolean(state, webPad());
        return 1;
    });
    // The games use LuaJIT bit operations on 24-bit colors and progress masks.
    const luaL_Reg bit[] = {
        {"band", [](lua_State *s) { lua_pushinteger(s, luaL_checkint(s, 1) & luaL_checkint(s, 2)); return 1; }},
        {"bor", [](lua_State *s) { lua_pushinteger(s, luaL_checkint(s, 1) | luaL_checkint(s, 2)); return 1; }},
        {"lshift", [](lua_State *s) { lua_pushinteger(s, luaL_checkint(s, 1) << luaL_checkint(s, 2)); return 1; }},
        {"rshift", [](lua_State *s) { lua_pushinteger(s, luaL_checkint(s, 1) >> luaL_checkint(s, 2)); return 1; }},
        {nullptr, nullptr}
    };
    luaL_register(L, "bit", bit);
    lua_pop(L, 1);
}
