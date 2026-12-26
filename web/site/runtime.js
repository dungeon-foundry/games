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
  const [data] = await Promise.all([cartridge(game), loadRuntime(game.folder ? 'love' : game.id)])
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
