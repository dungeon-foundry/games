import { mountSaves } from './saves.js'

async function cartridge(game) {
  if (!game.folder) return
  const response = await fetch(game.id + '.love')
  if (!response.ok) throw Error('Game download failed')
  return new Uint8Array(await response.arrayBuffer())
}

function loadRuntime(name) {
  return new Promise((resolve, reject) => {
    const script = document.createElement('script')
    script.src = name + '.js'
    script.onload = resolve
    script.onerror = reject
    document.head.append(script)
  })
}

export async function start(game, canvas, letters, onFrame, warn, fail) {
  const [data] = await Promise.all([cartridge(game), loadRuntime(game.engine || (game.folder ? 'love' : game.id))])
  if (game.engine === 'godot') {
    if (!window.Engine.isWebGLAvailable(2) || !window.DecompressionStream) {
      throw Error('WebGL 2 and gzip decompression required')
    }
    window.arcade = { onFrame, warn }
    const engine = new window.Engine({
      executable: game.engine, mainPack: game.id + '.pck', canvas, canvasResizePolicy: 0,
      // IDBFS syncs a whole mount. Keep Quiver Deep's existing /userfs database.
      persistentPaths: game.id === 'cairn-key' ? ['/userfs/godot/app_userdata/Cairn Key'] : undefined,
      onExit: code => code ? fail() : onFrame(0, false, true),
    })
    const title = document.title
    await engine.startGame()
    document.title = title
    return window.arcade
  }
  return window.Arcade({
    canvas, onFrame, letters, keys: game.keys || '    ',
    arguments: data ? ['game.love'] : [],
    preRun: [module => {
      module.ENV.SDL_EMSCRIPTEN_KEYBOARD_ELEMENT = '#canvas'
      module.resetSave = mountSaves(module, game, warn)
      if (data) module.FS.writeFile('/game.love', data)
    }],
    onAbort: fail,
    print(line) {
      if (/^(Game error:|Error:)/.test(line)) fail(line)
    },
  })
}
