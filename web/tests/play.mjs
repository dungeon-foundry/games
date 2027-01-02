import assert from 'node:assert/strict'
import { isDeepStrictEqual } from 'node:util'
import { chromium, firefox, webkit } from 'playwright'
import { games } from '../site/games.js'

const [, , url, ...engines] = process.argv
const saveKey = game => `pixel-arcade/${game.saveVersion ?? 1}/${game.id}`
const snapshot = page => page.evaluate(() => ({ ...localStorage }))

// Instrument real audio output and supply a standard controller in a disposable
// browser context. No test hooks, save fixtures or mocked game code ship.
function instruments() {
  const sources = []
  window.audioState = () => sources[0]?.context.state
  const connect = AudioNode.prototype.connect
  AudioNode.prototype.connect = function (node, ...args) {
    if (node === this.context.destination) {
      const meter = this.context.createAnalyser()
      connect.call(this, meter)
      sources.push(meter)
    }
    return connect.call(this, node, ...args)
  }
  window.audible = false
  const samples = new Float32Array(2048)
  function listen() {
    for (const meter of sources) {
      meter.getFloatTimeDomainData(samples)
      if (samples.some(n => Math.abs(n) > .001)) {
        window.audible = true
        return
      }
    }
    requestAnimationFrame(listen)
  }
  requestAnimationFrame(listen)

  let pad
  Object.defineProperty(navigator, 'getGamepads', { value: () => [pad] })
  window.controller = (index, value, id) => {
    if (index < 0) { pad = null; return }
    pad ??= {
      index: 0, id, mapping: 'standard', axes: [0, 0],
      buttons: Array.from({ length: 16 }, () => ({ pressed: false })),
    }
    if (index >= 16) pad.axes[index - 16] = value
    else pad.buttons[index].pressed = Boolean(value)
  }
}

async function switchTabs(page) {
  await page.evaluate(() => {
    Object.defineProperty(document, 'hidden', { value: true, configurable: true })
    document.dispatchEvent(new Event('visibilitychange'))
  })
  await page.waitForFunction(() => window.audioState() === 'suspended')
  await page.evaluate(() => {
    delete document.hidden
    document.dispatchEvent(new Event('visibilitychange'))
  })
  await frames(page)
}

const frames = (page, count = 4) => page.evaluate(async count => {
  for (let i = 0; i < count; i++) await new Promise(requestAnimationFrame)
}, count)

async function pad(page, index, value, id = 'Xbox Wireless Controller') {
  await page.evaluate(args => window.controller(...args), [index, value, id])
  await frames(page)
}

async function tap(page, index, value = 1) {
  await pad(page, index, value)
  await pad(page, index, 0)
}

async function key(page, code, delay = 85) {
  await page.keyboard.press(code, { delay })
  await frames(page)
}

// Send printed letters and physical codes in one task, before the next game tick.
async function letters(page, ...keys) {
  await page.evaluate(keys => {
    for (const [key, code] of keys) {
      for (const type of ['keydown', 'keyup']) {
        document.activeElement.dispatchEvent(new KeyboardEvent(type, {
          key, code, keyCode: key.toUpperCase().charCodeAt(0), bubbles: true, cancelable: true,
        }))
      }
    }
  }, keys)
  await frames(page)
}

async function click(page, button = 'left') {
  await page.locator('canvas').click({ button })
  await frames(page)
}

async function ready(page) {
  await page.waitForSelector('canvas.ready')
  await frames(page)
  assert.deepEqual(await page.locator('canvas').evaluate(canvas => [
    document.activeElement === canvas, canvas.width, canvas.height,
    Math.abs(canvas.clientWidth / canvas.clientHeight - 4 / 3) < .01,
  ]), [true, 640, 480, true])
  // Sample a real painted frame before WebGL swaps the back buffer.
  await page.waitForFunction(() => {
    const sample = document.createElement('canvas').getContext('2d')
    sample.imageSmoothingEnabled = false
    sample.drawImage(document.querySelector('canvas'), 0, 0, 128, 96)
    const pixels = sample.getImageData(0, 0, 128, 96)
    return new Set(new Uint32Array(pixels.data.buffer)).size > 16
  })
}

async function paused(page, expected) {
  await page.waitForSelector('#pause[aria-pressed="' + expected + '"]')
}

// Decode only fields that demonstrate gameplay and a restored setting. The
// games themselves validate checksums, versions and rotating slot order.
function latest(game, raw) {
  const records = Object.values(JSON.parse(raw)).map(text => {
    const b = Buffer.from(text, 'base64')
    if (game.id === 'monster-garden') {
      return { seq: b.readUInt32LE(4), progress: b.readUInt32LE(12), mute: b.readUInt32LE(40) }
    }
    if (game.id === 'pocket-digger') {
      return { seq: b.readUInt32LE(4), progress: b[13], mute: b[14], board: b[12], beds: b[17] }
    }
    const lines = b.toString().split('\n')
    const line = lines[game.id === 'boom-caves' ? 1 : 0]
    const [format, ...values] = line.split('#')[0].split(' ')
    if (format === 'BF1' || format === 'BF2') return { seq: +values[0], progress: +values[1], mute: +values[2], seed: values[3] }
    if (format === 'LS1') {
      return { seq: +values[0], progress: +values[1], x: +values[2], fireflies: +values[3], mute: +values[4] }
    }
    if (format === 'BOOM2') return { seq: +values[0], progress: +values[5], mute: +values[3], board: lines.at(-2) }
    if (format === 'SS1' || format === 'SS2') return { seq: +values[0], bed: +values[1], progress: +values[6], mute: +values[5],
      cursor: +values[9], tile: +values[11][values[9] - 1] }
    const [sound, progress] = { DC1: [5, 9], TD1: [10, 2] }[format]
    return { seq: +values[0], progress: +values[progress], mute: +values[sound] }
  })
  return records.sort((a, b) => b.seq - a.seq)[0]
}

async function mute(page, game) {
  if (game.id === 'pocket-digger') {
    for (let i = 0; i < 3; i++) await key(page, 'ArrowUp')
    await key(page, 'Space')
  } else await key(page, 'm')
}

// Use a real first checkpoint in this disposable profile. On seed zero,
// head south past the chest site to draw two more slimes into range.
async function quiverMeadow(page) {
  await key(page, 'Escape')
  await key(page, 'ArrowUp')
  await page.keyboard.press('c')
  await page.waitForSelector('#quiver-deep:focus')
  await page.evaluate(async () => {
    const request = op => new Promise((resolve, reject) => {
      op.onsuccess = () => resolve(op.result)
      op.onerror = () => reject(op.error)
    })
    const db = await request(indexedDB.open('/userfs'))
    const slot = '/userfs/godot/app_userdata/Quiver Deep/quiver-1.sav'
    const row = await request(db.transaction('FILE_DATA').objectStore('FILE_DATA').get(slot))
    const record = JSON.parse(new TextDecoder().decode(row.contents).split('\n')[1])
    record.run.seed = 0
    const text = JSON.stringify(record)
    const bytes = new TextEncoder()
    const digest = await crypto.subtle.digest('SHA-256', bytes.encode(text))
    const hash = Array.from(new Uint8Array(digest), b => b.toString(16).padStart(2, '0')).join('')
    row.contents = bytes.encode(hash + '\n' + text)
    await request(db.transaction('FILE_DATA', 'readwrite').objectStore('FILE_DATA').put(row, slot))
    db.close()
  })
  await page.locator('#quiver-deep').click()
  await ready(page)
}

async function quiverMap(page, minHero = 0) {
  const markers = await page.waitForFunction(minHero => {
    const ctx = document.createElement('canvas').getContext('2d')
    const canvas = document.querySelector('canvas')
    ctx.canvas.width = 84
    ctx.canvas.height = 68
    function crop(x, y, w, h) {
      ctx.canvas.width = w
      ctx.canvas.height = h
      ctx.drawImage(canvas, x, y, w, h, 0, 0, w, h)
      return ctx.canvas.toDataURL()
    }
    ctx.drawImage(canvas, 544, 12, 84, 68, 0, 0, 84, 68)
    const pixels = ctx.getImageData(0, 0, 84, 68).data
    let hero, chest
    for (let i = 0; i < pixels.length; i += 4) {
      if (pixels[i] !== 255) continue
      if (pixels[i + 1] === 228) hero = i / 4
      if (pixels[i + 1] === 156) chest = i / 4
    }
    if (hero >= minHero) {
      return { hero, chest, map: ctx.canvas.toDataURL(), bow: crop(142, 14, 20, 20), goal: crop(10, 48, 78, 30) }
    }
  }, minHero)
  return markers.jsonValue()
}

async function godotBlockedStorage(browser, id) {
  const page = await browser.newPage()
  await page.addInitScript(() => {
    IDBFactory.prototype.open = () => { throw new DOMException('Blocked', 'SecurityError') }
  })
  await page.goto(url + '?play=' + id)
  await ready(page)
  if (id === 'cairn-key') assert.ok(await page.locator('#warning').isHidden())
  else await page.locator('#warning').waitFor()
  await key(page, 'Escape')
  await paused(page, true)
  await key(page, 'z')
  await paused(page, false)
  await page.close()
}

// A running game flushes asynchronously. Wait for the requested checkpoint in IndexedDB.
async function godotSaves(page, title, minSeq = 0) {
  const slots = () => page.evaluate(async title => {
    const read = op => new Promise((resolve, reject) => {
      op.onsuccess = () => resolve(op.result)
      op.onerror = () => reject(op.error)
    })
    const folder = '/userfs/godot/app_userdata/' + title
    const db = await read(indexedDB.open('/userfs'))
    const store = db.transaction('FILE_DATA').objectStore('FILE_DATA')
    const names = ['quiver-1.sav', 'quiver-2.sav']
    const rows = await Promise.all(names.map(name => read(store.get(folder + '/' + name))))
    db.close()
    return rows.filter(Boolean).map(row => JSON.parse(new TextDecoder().decode(row.contents).split('\n')[1]))
      .sort((a, b) => b.seq - a.seq)
  }, title)
  const deadline = Date.now() + 10000
  let saves = await slots()
  while ((saves[0]?.seq ?? 0) < minSeq) {
    assert.ok(Date.now() < deadline, title + ' did not flush checkpoint ' + minSeq)
    await frames(page)
    saves = await slots()
  }
  return saves
}

// The retired mount must remain byte-for-byte unchanged across launches.
async function islandFiles(page, seed = false) {
  return page.evaluate(async seed => {
    const folder = '/userfs/godot/app_userdata/Cairn Key'
    const names = ['cairn-1.sav', 'cairn-2.sav', 'cairn.tmp', 'quest0.sav', 'quest1.sav', 'quest.tmp']
    const read = op => new Promise((resolve, reject) => {
      op.onsuccess = () => resolve(op.result)
      op.onerror = () => reject(op.error)
    })
    const open = indexedDB.open(folder)
    open.onupgradeneeded = () => open.result.createObjectStore('FILE_DATA')
    const db = await read(open)
    if (seed) {
      const store = db.transaction('FILE_DATA', 'readwrite').objectStore('FILE_DATA')
      await Promise.all(names.map(name => read(store.add(new TextEncoder().encode(name), folder + '/' + name))))
    }
    const store = db.transaction('FILE_DATA').objectStore('FILE_DATA')
    const rows = await Promise.all(names.map(name => read(store.get(folder + '/' + name))))
    db.close()
    return rows.map(row => Array.from(row))
  }, seed)
}

// Read the gold selection border in an actual game frame.
async function classCard(page, index) {
  await page.waitForFunction(index => {
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 70 + 180 * index, 159, 1, 1, 0, 0, 1, 1)
    const [r, g, b] = ctx.getImageData(0, 0, 1, 1).data
    return r > 240 && g > 190 && b < 120
  }, index)
}

async function exitGodot(page, id) {
  await key(page, 'Enter')
  await paused(page, true)
  await key(page, 'ArrowUp')
  await page.keyboard.press('c')
  await page.waitForSelector('#' + id + ':focus')
}

async function godotTabs(browser) {
  console.log('Checking Quiver checkpoints alongside session-only Cairn runs')
  for (const order of [['cairn-key', 'quiver-deep'], ['quiver-deep', 'cairn-key']]) {
    const context = await browser.newContext()
    async function open(id) {
      const page = await context.newPage()
      await page.goto(url + '?play=' + id)
      await ready(page)
      return page
    }
    async function focus(page) {
      await page.bringToFront()
      await page.locator('canvas').focus()
      await frames(page)
      if (await page.locator('#pause').getAttribute('aria-pressed') === 'true') await key(page, 'Enter')
      await paused(page, false)
    }
    const tabs = {}
    for (const id of order) {
      tabs[id] = await open(id)
      if (id === 'quiver-deep') await godotSaves(tabs[id], 'Quiver Deep', 1)
    }
    const cairn = tabs['cairn-key']
    const quiver = await godotSaves(cairn, 'Quiver Deep')
    await focus(cairn)
    await key(cairn, 'Space')
    await key(cairn, 'c', 600)
    for (const id of order) {
      const page = tabs[id]
      await focus(page)
      await exitGodot(page, id)
      assert.deepEqual(await godotSaves(page, 'Quiver Deep'), quiver)
      await page.close()
    }
    const resumed = await open('quiver-deep')
    await exitGodot(resumed, 'quiver-deep')
    assert.deepEqual(await godotSaves(resumed, 'Quiver Deep'), quiver)
    await context.close()
  }
}

async function cairnIsland(page) {
  assert.ok(await page.locator('#reset').isHidden())
  assert.deepEqual(await page.locator('#controls kbd').allTextContents(), ['←↑↓→', 'WASD', 'C', 'Space', 'Z', 'Enter'])
  await classCard(page, 0)
  await key(page, 'ArrowRight', 450)
  await classCard(page, 1)
  await key(page, 'Space')
  await key(page, 'c', 1300)
  await exitGodot(page, 'cairn-key')
  const legacy = await islandFiles(page, true)
  await page.locator('#cairn-key').click()
  await ready(page)
  await classCard(page, 0)
  await pad(page, 0, 0, 'Nintendo Switch Pro Controller')
  assert.deepEqual(await page.locator('#controls .lit').allTextContents(), ['A', 'B'])
  await tap(page, 14)
  await classCard(page, 2)
  await tap(page, 1)
  await tap(page, 9)
  await paused(page, true)
  await key(page, 'Space')
  await paused(page, false)
  await letters(page, ['d', 'KeyD'], ['z', 'KeyZ'])
  await page.locator('canvas').blur()
  await paused(page, true)
  await page.locator('canvas').focus()
  await key(page, 'Enter')
  await paused(page, false)
  await exitGodot(page, 'cairn-key')
  assert.deepEqual(await islandFiles(page), legacy)
}

// Test the v11 material IDs out of cycle order so an accidental tap fails.
const water = 1, lava = 5, earth = 3, oil = 11, sand = 2, frost = 9, gas = 12, fire = 13
const wheel = [[1,-1,lava],[0,-1,fire],[-1,-1,gas],[-1,0,frost],
               [-1,1,sand],[0,1,oil],[1,1,earth],[1,0,water]]
const siltwakeHeader = 4 * (12 + 2 * 27 + 3 * 16 + 3 * 36 + 4 * 144 + 5 * 2)
const selection = b => (b[siltwakeHeader] & 15) === 15 ? b.readUInt32LE(28) : 1 + (b[siltwakeHeader] & 15)

const newestSiltwakeSlot = slots => Object.entries(slots).map(([name, data]) => {
  const b = Buffer.from(data, 'base64')
  return { name, buffer: b, seq: b.readUInt32LE(4), depth: b.readUInt32LE(20),
    world: b.readUInt32LE(24) }
}).sort((a, b) => b.seq - a.seq)[0]

// Dripping changes water and spring stock even with no input. Compare
// positions and lengths of one material at a time in the v11 grid.
const runsOf = ({ buffer }, material, masks = false) => {
  const runs = []
  let pos = 0, i = siltwakeHeader
  // Optional burned-site and Earth rows follow the last grid cell.
  for (; i < buffer.length - 4 && pos < 2016 * 1440;) {
    const run = buffer[i++]
    let n = 1 + (run & 15)
    if (n === 16) n += buffer[i++]
    if (run >> 4 === material) runs.push([pos, n])
    pos += n
  }
  assert.equal(pos, 2016 * 1440)
  if (masks) {
    // Burn and Earth masks precede device contents, valves and pieces.
    const end = buffer.length - 12 - 8 * buffer.readUInt32LE(buffer.length - 8)
    for (; i < end; i += 256) {
      const row = buffer.readUInt32LE(i)
      if (row >= 1440) return row < 2880
    }
    return false
  }
  return runs
}

function devices(buffer) {
  assert.match(buffer.toString('ascii', 0, 4), /^SWC[HI]$/)
  const count = buffer.readUInt32LE(buffer.length - 8)
  const first = buffer.length - 8 - 8 * count
  assert.deepEqual([buffer[first + 4], buffer[first + 12]], [5, 5], 'two default drains')
  assert.equal(buffer[first + 20], 3, 'wheel below the home shelf')
  assert.deepEqual(Array.from({ length: 9 }, (_, i) => buffer[first + 8 * (42 + i) + 4]),
    [2, 1, 1, 1, 1, 1, 1, 4, 5], 'dam, six planks, source and drain')
  return count - 51 // Surface drains, mill, shaft lamps, works and shipyard.
}

// Keep the cave and Build routes at their original coordinates. Go Home
// lands 17 cells west of the shelf. Walk there in 29 simulation ticks.
async function caveShelf(page) {
  await key(page, 'Escape')
  await key(page, 'ArrowDown')
  await key(page, 'Space')
  await paused(page, false)
  await page.evaluate(async () => {
    let now = performance.now()
    performance.now = () => now
    try {
      await new Promise(requestAnimationFrame)
      const right = type => document.activeElement.dispatchEvent(new KeyboardEvent(type,
        { key: 'ArrowRight', code: 'ArrowRight', bubbles: true, cancelable: true }))
      right('keydown')
      for (let i = 0; i < 29; i++) {
        now += 1000 / 60
        await new Promise(requestAnimationFrame)
      }
      right('keyup')
    } finally {
      delete performance.now
    }
  })
  await frames(page, 10)
  await key(page, 'Escape')
  await key(page, 'Escape')
}

async function siltwakeDesktop(page) {
  const name = saveKey(games.find(game => game.id === 'siltwake'))
  const latest = async () => newestSiltwakeSlot(JSON.parse(await page.evaluate(k => localStorage.getItem(k), name)))
  const canvas = page.locator('canvas')
  async function point(x, y, button) {
    const b = await canvas.boundingBox()
    await page.mouse.move(b.x + x * b.width / 320, b.y + y * b.height / 240)
    if (button) {
      await page.mouse.down({ button })
      await page.mouse.up({ button })
    }
    await frames(page)
  }
  await page.goto(url + '?play=siltwake')
  await ready(page)
  const deck = await latest()
  assert.equal(deck.depth, 33)
  await point(188, 130, 'left')
  await frames(page, 90)
  await key(page, 'Escape')
  const underway = await latest()
  assert.equal(underway.buffer.at(-75), 1, 'one click opens the launch gate')
  assert.ok(underway.buffer.readUInt32LE(16) < deck.buffer.readUInt32LE(16))
  await key(page, 'Escape')
  await caveShelf(page)
  const start = await latest()
  const x = start.buffer.readUInt32LE(16)
  await key(page, 'b')
  await page.getByText('Choose piece', { exact: true }).waitFor()
  await point(237, 18, 'left') // Splitter
  await point(160, 120, 'left') // Suit blocks the center.
  await point(220, 230, 'right') // Footer never edits terrain.
  await point(196, 118, 'left')
  await point(178, 118, 'left') // Outer square cannot toggle.
  await key(page, 'g')
  const piece = (await latest()).buffer
  assert.equal(devices(piece), 1)
  assert.deepEqual([...piece.subarray(-12, -8)], [9, 0, 0, 1])
  assert.equal(piece.readUInt16LE(piece.length - 16), x + 18)
  await point(221, 120, 'left')
  await key(page, 'Escape')
  assert.equal((await latest()).buffer.at(-11), 1)
  await point(200, 150, 'right')
  await paused(page, false)
  await page.reload()
  await ready(page)
  await page.setViewportSize({ width: 800, height: 600 })
  await key(page, 'b')
  await point(214, 118, 'right')
  // Dispatch each sequence in one task, before the next simulation tick.
  async function batch(...events) {
    await canvas.evaluate((c, events) => {
      const b = c.getBoundingClientRect()
      for (const event of events) {
        if (event === 'scroll') {
          c.dispatchEvent(new WheelEvent('wheel', { deltaY: 96, cancelable: true }))
        } else if (typeof event === 'string') {
          for (const type of ['keydown', 'keyup']) c.dispatchEvent(new KeyboardEvent(type, {
            key: event, code: 'Key' + event.toUpperCase(), bubbles: true, cancelable: true,
          }))
        } else {
          const [x, y, button = 0] = event
          const pos = { pointerType: 'mouse', button,
            clientX: b.x + b.width * x / 320, clientY: b.y + b.height * y / 240 }
          c.dispatchEvent(new PointerEvent('pointerdown', { ...pos, buttons: button ? 2 : 1 }))
          c.dispatchEvent(new PointerEvent('pointerup', pos))
        }
      }
    }, events)
    await frames(page)
  }
  const lavaSource = [215, 18], splitter = [237, 18]
  await point(281, 18, 'left') // Dirt on both sides of the intended square.
  await point(34, 172, 'left')
  await point(70, 172, 'left')
  await batch(lavaSource, [52, 172], 'scroll', splitter)
  await key(page, 'b')
  const single = await latest()
  assert.equal(single.buffer.at(-12), 8, 'later scroll and palette cannot widen a placement')
  assert.equal(devices(single.buffer), 1)
  const center = single.buffer.readUInt16LE(single.buffer.length - 16) +
    2016 * single.buffer.readUInt16LE(single.buffer.length - 14)
  for (const side of [-9, 9]) {
    assert.ok(runsOf(single, 3).some(([p, n]) => p <= center + side && center + side < p + n))
  }
  await key(page, 'b')
  await batch('scroll', [52, 172, 2], 'q')
  await key(page, 'b')
  assert.equal(devices((await latest()).buffer), 0)
  await key(page, 'b')
  await batch(splitter, 'q', [52, 172], 'e')
  await key(page, 'b')
  assert.equal((await latest()).buffer.at(-12), 8, 'only the key before the click selects')
  await key(page, 'b')
  await batch([52, 172, 2], 'scroll')
  await batch(lavaSource, 'scroll', [160, 100])
  await key(page, 'b')
  const overhead = (await latest()).buffer
  assert.equal(devices(overhead), 1)
  assert.equal(overhead.at(-12), 9, 'same-tick scroll then placement')
  await page.keyboard.down('f')
  await frames(page, 14)
  await key(page, 'Space')
  await frames(page, 19)
  await key(page, 'Escape')
  const held = await latest()
  assert.equal(held.buffer.at(-11), 1, 'held F with a second mining input switches only once')
  assert.ok(held.depth < start.depth)
  await page.keyboard.up('f')
  await key(page, 'Enter')
  await frames(page, 30)
  await key(page, 'b')
  await point(160, 100, 'right')
  await point(39, 18, 'left')
  await page.mouse.wheel(0, 96) // Wood
  await frames(page)
  await key(page, 'e')
  await key(page, 'q')
  await key(page, 'e') // A fixed gate stays put across Play.
  await point(52, 82)
  await page.mouse.down()
  await point(250, 154)
  await page.mouse.up()
  await key(page, 'b')
  const gate = (await latest()).buffer
  assert.equal(devices(gate), 1)
  assert.equal(gate.at(-12), 2)
  assert.equal(gate.readUInt16LE(gate.length - 16), x - 54)
  await key(page, 'b')
  await point(52, 82, 'right')
  await key(page, 'd', 1000)
  await point(39, 18, 'left')
  await point(65, 118, 'left')
  await point(66, 118, 'right')
  await key(page, 'g')
  assert.equal(devices((await latest()).buffer), 0, 'stable camera after travel')
  const beforeSpray = await latest()
  await page.setViewportSize({ width: 1280, height: 800 })
  await page.keyboard.down('x')
  await page.waitForTimeout(420)
  await point(222, 169)
  await page.keyboard.up('x')
  await frames(page)
  await point(270, 120, 'right')
  await frames(page, 25)
  await key(page, 'Escape')
  const sprayed = await latest()
  assert.equal(selection(sprayed.buffer), earth)
  assert.notDeepEqual(runsOf(sprayed, 3), runsOf(beforeSpray, 3))
  await point(200, 150, 'right')
  await point(270, 120)
  await key(page, 'a', 200)
  await key(page, 'Escape')
  const walked = (await latest()).buffer
  assert.ok(walked.readUInt32LE(16) < x)
  assert.equal(walked.readUInt32LE(40), 2, 'point right while walking left')
  await key(page, 'Enter')
  await page.keyboard.down('Shift')
  await frames(page, 8)
  await canvas.blur()
  await paused(page, true)
  assert.ok((await latest()).depth < start.depth)
  await page.keyboard.up('Shift')
  await canvas.focus()
  await key(page, 'Enter')
  await frames(page, 60)
  await key(page, 'Escape')
  assert.ok((await latest()).depth >= start.depth, 'blur releases boost')
  await key(page, 'Enter')
  await point(90, 120)
  await page.keyboard.down('f')
  await frames(page, 36)
  await key(page, 'Escape')
  const climbed = await latest()
  assert.ok(climbed.depth < start.depth - 12)
  assert.equal(climbed.buffer.readUInt32LE(44), 0, 'F aims up')
  await page.keyboard.up('f')
  await point(100, 120, 'right')
  await key(page, 'ArrowDown')
  await key(page, 'Escape')
  assert.equal((await latest()).buffer.readUInt32LE(44), 2, 'keyboard reclaims aim')
}

async function siltwakeLayout(page) {
  const viewport = page.viewportSize()
  for (const size of [{ width: 320, height: 300 }, { width: 800, height: 600 }, viewport]) {
    await page.setViewportSize(size)
    const screen = await page.locator('canvas').boundingBox()
    assert.ok(screen.width >= 180 && screen.y + screen.height <= size.height)
    assert.equal(await page.locator('#touch button:visible').count(), 11)
    const pad = await page.locator('#touch').boundingBox()
    assert.ok(pad.y + pad.height <= size.height)
  }
}

async function play(page, game) {
  const read = () => page.evaluate(key => localStorage.getItem(key), saveKey(game))
  await page.locator('#' + game.id).click()
  await ready(page)
  assert.equal(page.url(), url + '?play=' + game.id)
  assert.equal(await page.title(), game.title + ' · Dungeon Arcade')
  await paused(page, false)
  if (game.id === 'siltwake') {
    assert.ok(await page.locator('#reset').isVisible())
    assert.deepEqual(await page.locator('#controls kbd').allTextContents(),
      ['WASD', '←↑↓→', 'Space', 'C', 'V', 'Y', 'Shift', 'Z', 'F', 'X', 'R', 'B', 'G', 'Esc / Enter'])
    await siltwakeLayout(page)
    await caveShelf(page)
    const checkpoint = async () => newestSiltwakeSlot(JSON.parse(await read()))
    const cycle = page.locator('#face [data-pad="3"]')
    const button = await cycle.boundingBox()
    const x = button.x + button.width / 2, y = button.y + button.height / 2
    for (const [dx, dy, tool] of wheel) {
      await page.mouse.move(x, y)
      await page.mouse.down()
      await page.waitForTimeout(420)
      await page.mouse.move(x + dx * 24, y + dy * 24)
      await frames(page)
      await page.mouse.up()
      await page.locator('#pause').click()
      await paused(page, true)
      assert.equal(selection((await checkpoint()).buffer), tool, 'mouse wheel')
      await page.locator('#face [data-pad="1"]').click()
      await paused(page, false)
    }
    const initial = await checkpoint()
    await cycle.click()
    await page.locator('#face [data-pad="2"]').click({ delay: 120 })
    await frames(page, 24)
    await cycle.click()
    const rocks = slot => runsOf(slot, 3)
    const stream = runsOf(initial, 1)
    for (const y of [20, 30, 38]) {
      const cell = y * 2016 + initial.buffer.readUInt32LE(siltwakeHeader - 20)
      assert.ok(stream.some(([start, n]) => start <= cell && cell < start + n), 'flow below the side spring')
    }
    await page.locator('canvas').blur()
    await paused(page, true)
    const intact = await checkpoint()
    assert.equal(selection(intact.buffer), oil)
    assert.notDeepEqual(rocks(intact), rocks(initial), 'mouse Y builds with Earth after one X click')
    await page.locator('canvas').focus()
    await key(page, 'Enter')
    await paused(page, false)
    await key(page, 'ArrowDown')
    await key(page, 'Escape')
    await paused(page, true)
    const launchDepth = (await checkpoint()).depth
    await page.locator('canvas').hover()
    await page.mouse.down()
    await paused(page, false)
    await frames(page, 35)
    await page.mouse.up()
    await key(page, 'Escape')
    await paused(page, true)
    assert.deepEqual(rocks(await checkpoint()), rocks(intact), 'holding Resume must not mine')
    await key(page, 'Escape')
    await paused(page, false)
    await letters(page, ['c', 'KeyC'])
    await frames(page, 35)
    await key(page, 'Escape')
    await paused(page, true)
    const beforeCut = await read()
    const slots = JSON.parse(beforeCut)
    const cut = newestSiltwakeSlot(slots)
    assert.notDeepEqual(rocks(cut), rocks(intact), 'fresh swing must break the shelf')
    assert.deepEqual(Object.keys(slots).sort(), game.slots)
    assert.ok(Object.values(slots).every(data => runsOf({ buffer: Buffer.from(data, 'base64') }, earth, true)))
    assert.ok(cut.depth > launchDepth, 'one swing must let the diver fall below the shelf')
    // Pause checkpoints the first cut. Deepen the shaft with
    // no pause and leave before the next periodic save.
    await key(page, 'Escape')
    await key(page, 'Space', 400)
    assert.equal(await read(), beforeCut)
    await page.reload()
    await ready(page)
    const reloaded = await checkpoint()
    assert.ok(reloaded.depth > cut.depth, 'pagehide saved the fall into the new shaft')
    await key(page, 'Escape')
    const active = await checkpoint()
    // A submerged diver can float up between reload and the first pause.
    assert.ok(active.seq > reloaded.seq)
    const elapsed = active.buffer.readUInt32LE(8) - reloaded.buffer.readUInt32LE(8)
    assert.ok(elapsed >= 0 && Math.abs(active.depth - reloaded.depth) <= elapsed + 1)
    assert.equal(active.world, cut.world)
    assert.notDeepEqual(rocks(active), rocks(intact), 'the tunnel survives a reload')
    await key(page, 'ArrowDown')
    await key(page, 'ArrowDown')
    await key(page, 'Space')
    await key(page, 'Space') // Default selection cancels.
    await paused(page, true)
    assert.equal((await checkpoint()).world, cut.world)
    await key(page, 'ArrowDown')
    await key(page, 'ArrowDown')
    await key(page, 'Space')
    await key(page, 'ArrowRight')
    await page.keyboard.down('Space')
    await paused(page, false)
    await frames(page, 35)
    const fresh = await checkpoint()
    assert.notEqual(fresh.world, cut.world)
    assert.notDeepEqual(rocks(fresh), rocks(intact), 'new layout')
    await page.keyboard.up('Space')
    await pad(page, 9, 0)
    await tap(page, 9)
    await paused(page, true)
    assert.deepEqual(rocks(await checkpoint()), rocks(fresh), 'holding confirm must leave the new cave intact')
    await tap(page, 17, -.9)
    await key(page, 'Space')
    await page.waitForSelector('#siltwake:focus')
    const saved = await checkpoint()
    await page.locator('#siltwake').click()
    await ready(page)
    await key(page, 'Escape')
    await paused(page, true)
    const deck = await checkpoint()
    assert.ok(deck.seq > saved.seq, 'reopened game wrote a fresh checkpoint')
    assert.equal(deck.depth, 33)
    assert.equal(devices(deck.buffer), 0)
    await key(page, 'Escape')
    await caveShelf(page)
    await key(page, 'Escape')
    const reopened = await checkpoint()
    assert.deepEqual(rocks(reopened), rocks(fresh), 'new world persists')
    assert.equal(reopened.world, fresh.world)
    await key(page, 'Escape')
    await paused(page, false)
    // Walk into the starter wall and send a single tap between frames.
    const startX = reopened.buffer.readUInt32LE(16)
    assert.ok(Math.abs(startX - 1008) < 84 && Math.abs(reopened.depth - 720) < 60)
    const wall = reopened.depth * 2016 + startX + 24
    const hasWall = slot => rocks(slot).some(([start, n]) => start <= wall && wall < start + n)
    assert.ok(hasWall(reopened))
    await key(page, 'ArrowRight', 1000)
    await letters(page, ['c', 'KeyC'])
    await frames(page, 100)
    await key(page, 'Escape')
    await paused(page, true)
    assert.ok(!hasWall(await checkpoint()), 'one tap opens the wall by the wheel')
    await key(page, 'Escape')
    await paused(page, false)
    await key(page, 'ArrowDown')
    await key(page, 'Space', 400)
    await key(page, 'v')
    await paused(page, false)
    await key(page, 'Escape')
    await key(page, 'ArrowUp')
    await key(page, 'Space')
    await page.waitForSelector('#siltwake:focus')
    // A bad binary slot must not hide a saved descent.
    const damaged = JSON.parse(await read())
    damaged[newestSiltwakeSlot(damaged).name] = 'YnJva2Vu'
    await page.evaluate(([k, data]) => localStorage.setItem(k, JSON.stringify(data)), [saveKey(game), damaged])
    await page.locator('#siltwake').click()
    await ready(page)
    await key(page, 'Escape')
    const repaired = Object.values(JSON.parse(await read())).map(data => Buffer.from(data, 'base64'))
    assert.ok(repaired.every(record => record.readUInt32LE(20) > reopened.depth))
    await key(page, 'ArrowUp')
    const intactSave = await read()
    await fillStorage(page)
    await key(page, 'Space')
    await page.getByText(/Make space/).waitFor()
    assert.equal(await read(), intactSave)
    await key(page, 'z')
    await paused(page, true)
    await page.evaluate(() => { Storage.prototype.setItem = window.restore })
    await key(page, 'Space')
    await page.waitForSelector('#siltwake:focus')
    return
  }
  if (game.id === 'cairn-key') return cairnIsland(page)
  if (game.id === 'quiver-deep') {
    assert.ok(await page.locator('#reset').isHidden())
    await quiverMeadow(page)
    const opening = await quiverMap(page)
    const top = await page.evaluate(() => scrollY)
    // The opening slime takes four hits. Holding C through several reloads fires only once.
    await key(page, 'c', 1100)
    await key(page, 'Space', 350)
    await key(page, 'c', 350)
    assert.equal((await quiverMap(page)).goal, opening.goal)
    await key(page, 'Space', 400)
    assert.notEqual((await quiverMap(page)).goal, opening.goal)
    await page.keyboard.down('s')
    await quiverMap(page, opening.hero + 10 * 84)
    await page.keyboard.up('s')
    for (let i = 0; i < 20 && !(await quiverMap(page)).chest; i++) await key(page, 'c', 180)
    assert.ok((await quiverMap(page)).chest)
    await page.keyboard.down('Space')
    await page.keyboard.down('w')
    await page.locator('#pause:disabled').waitFor()
    await page.keyboard.up('w')
    await page.keyboard.down('Space') // Repeat cannot choose a bow.
    await frames(page)
    await page.keyboard.up('Space')
    for (let i = 0; i < 3; i++) await key(page, 'c')
    assert.ok(await page.locator('#pause').isDisabled())
    // Review keeping the current bow, cancel, then pick the first new one.
    await key(page, 'ArrowLeft')
    await page.keyboard.down('Space')
    await frames(page)
    await letters(page, ['z', 'KeyZ']) // Fresh Back while Space is still down.
    await page.keyboard.up('Space')
    await frames(page)
    assert.ok(await page.locator('#pause').isDisabled())
    await key(page, 'ArrowRight')
    // A fresh tap can start and finish between frames.
    await letters(page, [' ', 'Space'])
    assert.ok(await page.locator('#pause').isDisabled())
    await key(page, 'z')
    await page.keyboard.down('Space')
    await frames(page)
    await page.keyboard.down('Space') // Repeat cannot confirm the review.
    await frames(page)
    assert.ok(await page.locator('#pause').isDisabled())
    // A real release and fresh press can arrive within a single frame.
    await page.evaluate(() => {
      for (const type of ['keyup', 'keydown']) {
        document.activeElement.dispatchEvent(new KeyboardEvent(type, {
          key: ' ', code: 'Space', bubbles: true, cancelable: true,
        }))
      }
    })
    await page.locator('#pause:enabled').waitFor()
    await page.keyboard.up('Space')
    assert.equal(await page.evaluate(() => scrollY), top)
    await key(page, 'Enter')
    await paused(page, true)
    await key(page, 'Space')
    await paused(page, false)
    await key(page, 'Escape')
    await paused(page, true)
    await key(page, 'z')
    await paused(page, false)
    // Face back into the open meadow. A stationary dodge must move the marker.
    await key(page, 'w')
    const before = await quiverMap(page)
    assert.notEqual(before.bow, opening.bow)
    await key(page, 'z', 250)
    assert.notEqual((await quiverMap(page)).hero, before.hero)
    await paused(page, false)
    await pad(page, 0, 0, 'Nintendo Switch Pro Controller')
    assert.deepEqual(await page.locator('#controls .lit').allTextContents(), ['A', 'B'])
    await tap(page, 9)
    await paused(page, true)
    await tap(page, 0)
    await paused(page, false)
    await tap(page, 9)
    await paused(page, true)
    await tap(page, 13)
    await tap(page, 12)
    await tap(page, 1)
    await paused(page, false)
    await page.locator('canvas').blur()
    await paused(page, true)
    await page.locator('canvas').focus()
    await frames(page) // Neutral sample after refocusing.
    await tap(page, 17, -.95) // Wrap up to Quit using the stick.
    await page.evaluate(() => window.controller(1, 1))
    await page.waitForSelector('#quiver-deep:focus')
    // Reload after choosing a bow and compare what the player sees.
    await page.locator('#quiver-deep').click()
    await ready(page)
    await page.reload()
    await ready(page)
    const restored = await quiverMap(page)
    assert.equal(restored.map, opening.map)
    assert.equal(restored.bow, before.bow)
    assert.ok(await page.locator('#warning').isHidden())
    await page.goto(url)
    return
  }
  if (game.id === 'bellforge') {
    await key(page, 'Space')
    await key(page, 'd')
    await key(page, 'c', 450)
    await key(page, 'z')
    await key(page, 'Escape')
    await paused(page, true)
    await key(page, 'm')
    const saved = latest(game, await read())
    assert.equal(saved.mute, 1)
    assert.equal(saved.progress, 1)
    await page.reload()
    await ready(page)
    await pad(page, 0, 0)
    await tap(page, 8)
    const restored = latest(game, await read())
    assert.ok(restored.seq > saved.seq)
    assert.equal(restored.mute, 0)
    assert.equal(restored.seed, saved.seed)
    assert.deepEqual(Object.keys(JSON.parse(await read())).sort(), game.slots)
    await resetSave(page, game)
    await pad(page, 0, 0, 'Nintendo Switch Pro Controller')
    await tap(page, 1)
    await tap(page, 15)
    await tap(page, 16, .95)
    await tap(page, 0)
    await tap(page, 1)
    assert.deepEqual(await page.locator('#controls .lit').allTextContents(), ['A', 'B'])
    await tap(page, 9)
    await paused(page, true)
    await tap(page, 17, -.95)
    // Save and exit replaces the page before a controller release can run.
    await page.evaluate(() => window.controller(1, 1))
    await page.waitForSelector('#bellforge:focus')
    return
  }
  if (game.id === 'crate-quay') {
    const current = async () => Object.values(JSON.parse(await read())).map(s => atob(s).split('#')[0])
      .sort((a, b) => +b.split(' ')[1] - +a.split(' ')[1])[0]
    await key(page, 'd')
    assert.match(await current(), / 1 3 R$/)
    await page.getByRole('button', { name: 'Undo', exact: true }).click()
    await frames(page)
    assert.match(await current(), / 1  $/)
    await pad(page, 0, 0)
    await tap(page, 15)
    await page.waitForTimeout(200) // Let the winning push land before picking Next.
    await tap(page, 1)
    assert.match(await current(), / 2 3 $/)
    await tap(page, 16, .95)
    assert.match(await current(), / 2 3 R$/)
    await tap(page, 0)
    assert.match(await current(), / 2 3 $/)
    await tap(page, 9)
    await paused(page, true)
    await tap(page, 9)
    await paused(page, false)
    await resetSave(page, game)
    await key(page, 'Escape')
    await key(page, 'ArrowUp')
    await page.keyboard.press('Space')
    await page.waitForSelector('#crate-quay:focus')
    return
  }
  if (game.id === 'sunken-summit') await key(page, 'Enter')
  const playKey = game.actions[0][0]
  if (game.id === 'duck-and-cover') {
    const keys = await page.locator('#controls kbd').allTextContents()
    assert.deepEqual(keys.filter(key => /^[ZXCV]$/.test(key)), ['Z', 'X', 'V'])
    // Choose three rivals, then start Adventure and lay a timed egg.
    for (const code of ['s', 'd', 'w', playKey]) await key(page, code)
  }
  if (game.id === 'boom-caves') {
    // Physical Q/M must not quit or mute on a Cyrillic keyboard.
    const original = await read()
    await letters(page, ['й', 'KeyQ'], ['ь', 'KeyM'])
    assert.equal(await read(), original)
    // AZERTY A and M, including a second press after release.
    await letters(page, ['a', 'KeyQ'], ['m', 'Semicolon'])
    assert.equal(latest(game, await read()).mute, 1)
    await letters(page, ['A', 'KeyQ'], ['M', 'Semicolon'])
    await key(page, 'w')
    const aimed = latest(game, await read())
    assert.equal(aimed.mute, 0)
    assert.match(aimed.board, /^0 10 5 /)
    await key(page, 'd')
    await key(page, 'd')
    await key(page, 's')
  }
  const before = await read()
  await click(page)
  if (game.id === 'monster-garden' || game.id === 'boom-caves') {
    // Let the first shot clear the wave or settle the bomb.
    await page.waitForFunction(([key, old]) => localStorage.getItem(key) !== old, [saveKey(game), before])
  }
  if (game.id === 'sprout-spout') {
    const placed = await read()
    assert.equal(latest(game, placed).progress, 2, 'pour in progress')
    await page.waitForFunction(([key, old]) => localStorage.getItem(key) !== old, [saveKey(game), placed])
    assert.equal(latest(game, await read()).progress, 1, 'placement alone should bloom')
    await key(page, 'b') // Return to the solved bed.
    await click(page, 'right')
    assert.equal(latest(game, await read()).tile, 3, 'turn the placed pipe')
    await letters(page, ['b', 'KeyB'], ['y', 'KeyZ']) // Undo reconnects the pipes. Skip the pour.
    await key(page, 'b') // Return to editing.
    await letters(page, ['b', 'KeyB'], ['x', 'KeyX']) // Undo placement, then turn the loose pipe.
    const empty = latest(game, await read())
    assert.equal(empty.tile, 0)
    await key(page, 'b') // Undo the turn.
    await letters(page, ['a', 'KeyQ']) // AZERTY
    assert.equal(latest(game, await read()).cursor, empty.cursor - 1)
    await key(page, 'd')
    // QWERTZ: place, then skip the automatic pour.
    await letters(page, ['z', 'KeyY'], ['y', 'KeyZ'])
  } else if (game.id === 'tiny-dungeon') {
    // After cutting the vines, walk diagonally through the arch.
    await page.keyboard.down('w')
    await page.keyboard.down('d')
    await page.waitForFunction(k => localStorage.getItem(k), saveKey(game))
    await page.keyboard.up('d')
    await page.keyboard.up('w')
  } else {
    await key(page, 'd', 330)
    if (game.id === 'sunken-summit') {
      // Landing, not the jump itself, commits the new ledge.
      await page.waitForFunction(k => localStorage.getItem(k), saveKey(game))
    }
  }
  await page.waitForFunction(() => window.audible)
  if (game.id === 'sprout-spout') {
    await key(page, 'b')
    assert.equal(latest(game, await read()).progress, 0, 'Back leaves the solved bed editable')
    await page.reload()
    await ready(page)
    await key(page, 'y')
    const replay = await read()
    assert.equal(latest(game, replay).progress, 2, 'manual replay should checkpoint the pour')
    await page.reload()
    await ready(page)
    assert.ok(await read() === replay, 'reload should preserve the pending replay')
    await page.waitForFunction(([key, old]) => localStorage.getItem(key) !== old, [saveKey(game), replay])
    assert.equal(latest(game, await read()).progress, 1, 'interrupted replay should bloom on reload')
  }
  const pauseKey = game.pause === 'Esc' ? 'Escape' : game.pause
  await key(page, pauseKey)
  await paused(page, true)
  // Right is Back or Sunken Summit's Pick. Sprout uses left to pick.
  await click(page, game.id === 'sprout-spout' ? 'left' : 'right')
  await paused(page, false)
  await key(page, pauseKey)
  await paused(page, true)
  await mute(page, game)
  await page.waitForFunction(key => localStorage.getItem(key), saveKey(game))
  const raw = await read()
  const saved = latest(game, raw)
  assert.equal(saved.mute, 1, game.id)
  if (game.id === 'pocket-digger') assert.ok(saved.progress === 45)
  else assert.equal(saved.progress, { 'duck-and-cover': 3, 'sunken-summit': 2 }[game.id] || 1, game.id)
  assert.equal(await page.locator('#warning').isVisible(), false)
  // A browser can deliver another frame while navigation is pending.
  await page.evaluate(() => dispatchEvent(new Event('beforeunload')))
  await frames(page)
  assert.ok(await read() === raw, 'navigation must not rotate the backup')
  await page.reload()
  await ready(page)
  assert.ok(await read() === raw, 'launch must not replace a checkpoint')
  if (game.id === 'sunken-summit') await key(page, 'Enter')
  if (game.id === 'pocket-digger') await key(page, pauseKey)
  await mute(page, game)
  const restored = latest(game, await read())
  assert.ok(restored.seq > saved.seq)
  assert.equal(restored.mute, 0, 'second toggle must use the restored setting')
  assert.equal(restored.progress, saved.progress)
  if (game.id === 'pocket-digger') await key(page, pauseKey)
  if (game.id === 'duck-and-cover') await key(page, playKey)
  await paused(page, false)

  await pad(page, 9, 1) // A held control on first connection must be inert.
  await pad(page, 9, 0)
  await paused(page, false)
  await tap(page, 9)
  await paused(page, true)
  const confirm = game.id === 'sunken-summit' ? 1 : game.actions[0][1]
  assert.equal(await page.locator('#controls-title').textContent(), 'Controller')
  assert.equal(await page.locator('.cluster .lit').first().textContent(), 'ABXY'[game.actions[0][1]])
  await tap(page, 13) // D-pad down
  await tap(page, 17, -.92) // Left stick up, back to Resume
  await tap(page, confirm)
  await paused(page, false)

  await switchTabs(page)
  await paused(page, true)
  await key(page, 'Space')
  await page.waitForFunction(() => window.audioState() === 'running')
  await paused(page, false)

  await pad(page, 9, 1)
  await paused(page, true)
  await page.evaluate(() => window.dispatchEvent(new Event('blur')))
  await frames(page)
  await pad(page, 9, 0)
  await paused(page, true)
  await page.locator('#pause').click()
  await paused(page, false)
  await pad(page, -1)
  await paused(page, true)
  await page.locator('#pause').click()
  await paused(page, false)
  assert.equal(await page.locator('#controls-title').textContent(), 'Keyboard + mouse')
  // Lose the key-up while outside the page, then press the very same key.
  await frames(page) // Let the game consume the on-screen Start release.
  await page.keyboard.down(pauseKey)
  await paused(page, true)
  await page.evaluate(() => {
    document.querySelector('canvas').blur()
    addEventListener('keyup', e => e.stopImmediatePropagation(), { capture: true, once: true })
  })
  await page.keyboard.up(pauseKey)
  await paused(page, true)
  await page.locator('#canvas').focus()
  await key(page, pauseKey)
  await paused(page, false)
  await page.locator('#back').click()
  await page.waitForSelector('#games a:focus')
  assert.equal(await page.evaluate(() => document.activeElement.id), game.id)
}

async function gallery(page) {
  const response = await page.goto(url)
  assert.equal(await page.title(), 'Dungeon Arcade')
  assert.equal(await page.locator('meta[property="og:title"]').getAttribute('content'), 'Dungeon Arcade')
  assert.match(await page.locator('meta[name="description"]').getAttribute('content'), /Dungeon Arcade/)
  assert.ok(await page.getByRole('heading', { name: 'Dungeon Arcade', exact: true }).isVisible())
  assert.match(response.headers()['content-security-policy'], /script-src 'self' 'wasm-unsafe-eval'/)
  for (const name of ['.git/config', 'arcade.py', 'publish/wrangler.json', '_headers']) {
    assert.equal((await page.request.get(url + name)).status(), 404)
  }
  assert.deepEqual(await page.locator('#games h2').allTextContents(), ['Top Picks', 'Other Games'])
  const picks = page.locator('#top-picks .game')
  assert.deepEqual(await picks.locator('strong').allTextContents(),
    ['Sunken Summit', 'Duck & Cover', 'Bellforge', 'Quiver Deep', 'Siltwake'])
  const top = await picks.evaluateAll(cards => cards.map(c => c.id))
  const others = games.filter(g => !top.includes(g.id))
  assert.equal(others.length, 7)
  assert.deepEqual(await page.locator('#all-games .game strong').allTextContents(), others.map(g => g.title))
  assert.deepEqual(await page.locator('.game').evaluateAll(cards => cards.map(c => c.id).sort()), games.map(g => g.id).sort())
  const ids = await page.locator('[id]').evaluateAll(nodes => nodes.map(node => node.id))
  assert.equal(new Set(ids).size, ids.length)
  assert.equal(games.length, 12)
  assert.equal(new Set(games.map(game => game.id)).size, 12)
  assert.ok(await page.locator('.game img').evaluateAll(imgs => imgs.every(i => i.naturalWidth === 640 && i.naturalHeight === 480)))
  for (const [width, height, rows] of [[320, 568, 3], [390, 844, 3], [768, 1024, 2], [1440, 900, 1]]) {
    await page.setViewportSize({ width, height })
    assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth))
    assert.equal(await picks.evaluateAll(cards => new Set(cards.map(c => c.offsetTop)).size), rows)
  }
  assert.equal(await page.evaluate(() => document.activeElement.id), 'sunken-summit')
  await key(page, 'ArrowRight')
  assert.equal(await page.evaluate(() => document.activeElement.id), 'duck-and-cover')
  await key(page, 'ArrowDown')
  assert.equal(await page.evaluate(() => document.activeElement.id), others[1].id)
  await key(page, 'ArrowUp')
  assert.equal(await page.evaluate(() => document.activeElement.id), 'duck-and-cover')
  await page.locator('#quiver-deep').focus()
  await key(page, 'ArrowRight')
  assert.equal(await page.evaluate(() => document.activeElement.id), 'siltwake')
  await key(page, 'ArrowDown')
  assert.equal(await page.evaluate(() => document.activeElement.id), others[3].id)
  await page.locator('#' + others[1].id).focus()
  await pad(page, 0, 0, 'Nintendo Switch Pro Controller')
  assert.equal(await page.locator('#play .lit').textContent(), 'B')
  await tap(page, 14)
  assert.equal(await page.evaluate(() => document.activeElement.id), others[0].id)
  await pad(page, 16, .95)
  assert.equal(await page.evaluate(() => document.activeElement.id), others[1].id)
  // Release the stick out of focus, then move in the same direction.
  await page.evaluate(() => {
    Object.defineProperty(document, 'hasFocus', { value: () => false, configurable: true })
    dispatchEvent(new Event('blur'))
  })
  await pad(page, 16, 0)
  await page.evaluate(() => { delete document.hasFocus })
  await frames(page)
  await tap(page, 16, .95)
  assert.equal(await page.evaluate(() => document.activeElement.id), others[2].id)
  await pad(page, -1)
}

async function galleryLaunches(browser) {
  // Keep the new checkpoint out of the first-play tests.
  const page = await browser.newPage()
  await page.goto(url)
  await page.locator('#quiver-deep').press('Space')
  await ready(page)
  assert.equal(await page.title(), 'Quiver Deep · Dungeon Arcade')
  await exitGodot(page, 'quiver-deep')
  await page.goto(url + '#pick-quiver-deep')
  await page.reload()
  await page.waitForSelector('#quiver-deep:focus')
  await page.keyboard.press('Enter')
  await ready(page)
  assert.equal(page.url(), url + '?play=quiver-deep')
  await page.locator('#back').click()
  await page.waitForSelector('#quiver-deep:focus')
  await page.locator('#quiver-deep').click()
  await page.waitForSelector('#player')
  await page.goBack()
  await page.waitForSelector('#quiver-deep:focus')
  await page.close()
}

function fillStorage(page) {
  return page.evaluate(() => {
    window.restore = Storage.prototype.setItem
    Storage.prototype.setItem = () => { throw new DOMException('Full', 'QuotaExceededError') }
  })
}

async function protection(page) {
  console.log('Checking repeated Save + Exit, stale tabs, quota, backups and blocked storage')
  const duck = games[0]
  const slot = saveKey(duck)
  const read = () => page.evaluate(k => localStorage.getItem(k), slot)
  // Exercise the same save format on browsers without typed-array base64.
  await page.addInitScript(() => {
    delete Uint8Array.fromBase64
    delete Uint8Array.prototype.toBase64
  })
  async function failedExit(original) {
    await key(page, 'ArrowUp') // Save + Exit
    for (let i = 0; i < 3; i++) {
      await key(page, 'z') // Try Again on the game's failure screen
      assert.equal(page.url(), url + '?play=' + duck.id)
      assert.equal(await page.locator('canvas.ready').isVisible(), true)
      assert.equal(await page.locator('#warning').isVisible(), true)
      assert.ok(await read() === original, 'failed exit overwrote progress')
    }
  }
  // AZERTY Q must use the game's save failure prompt and allow retry.
  const boom = games.find(g => g.id === 'boom-caves')
  await page.goto(url + '?play=' + boom.id)
  await ready(page)
  const checkpoint = () => page.evaluate(k => localStorage.getItem(k), saveKey(boom))
  const original = await checkpoint()
  await fillStorage(page)
  await letters(page, ['q', 'KeyA'])
  await paused(page, true)
  await page.getByText(/Make space/).waitFor()
  assert.equal(await checkpoint(), original)
  await page.evaluate(() => { Storage.prototype.setItem = window.restore })
  await page.locator('canvas').dispatchEvent('keydown', { key: 'Q', code: 'KeyA' })
  await page.waitForSelector('#boom-caves:focus')
  const beforeExit = latest(boom, original)
  const savedBoom = latest(boom, await checkpoint())
  assert.ok(savedBoom.seq > beforeExit.seq)
  assert.equal(savedBoom.board, beforeExit.board)

  await page.goto(url + '?play=' + duck.id)
  await ready(page)
  const previous = await read()
  const second = await page.context().newPage()
  await second.goto(page.url())
  await ready(second)
  await key(second, 'm')
  const updated = await second.evaluate(k => localStorage.getItem(k), slot)
  assert.ok(updated !== previous, 'second tab must make progress')
  await second.close()
  await page.bringToFront()
  await key(page, 'm')
  await page.getByText(/another tab/).waitFor()
  await failedExit(updated)

  await page.reload()
  await ready(page)
  await fillStorage(page)
  await key(page, 'm')
  await page.getByText(/Make space/).waitFor()
  await failedExit(updated)
  await page.evaluate(() => { Storage.prototype.setItem = window.restore })
  await key(page, 'z') // Real retry succeeds and returns to the gallery.
  await page.waitForSelector('#duck-and-cover:focus')
  const saved = latest(duck, updated)
  const retried = latest(duck, await read())
  assert.equal(retried.seq, saved.seq + 1)
  assert.equal(retried.mute, 0)
  assert.equal(saved.mute, 1)
  const good = duck.slots[saved.seq % 2]
  const backup = { [good]: JSON.parse(updated)[good] }
  const broken = { [duck.slots[1 - saved.seq % 2]]: '%' }
  for (const pair of [{ ...backup, ...broken }, { ...broken, ...backup }]) {
    const raw = JSON.stringify(pair)
    await page.goto(url)
    await page.evaluate(([k, v]) => localStorage.setItem(k, v), [slot, raw])
    await page.locator('#' + duck.id).click()
    await ready(page)
    await page.getByText(/stay untouched/).waitFor()
    // Only the valid muted backup produces a sound when M is pressed.
    await key(page, 'm')
    await page.waitForFunction(() => window.audible)
    await failedExit(raw)
  }
  for (const bad of ['{', '{}', '{"newer.dat":"AQ=="}', '{"nest0.dat":"%"}', '{"nest0.dat":"  "}']) {
    await page.goto(url)
    await page.evaluate(([k, v]) => localStorage.setItem(k, v), [slot, bad])
    await page.locator('#' + duck.id).click()
    await ready(page)
    await page.getByText(/stay untouched/).waitFor()
    await key(page, 'm')
    assert.ok(await read() === bad, 'unreadable save was overwritten')
  }
  // A full store on first launch must still allow retry. Mute and confirm
  // together to exercise both the game's save and the web autosave in one tick.
  await page.evaluate(k => localStorage.removeItem(k), slot)
  await page.reload()
  await ready(page)
  await fillStorage(page)
  await failedExit(null)
  await page.evaluate(() => { Storage.prototype.setItem = window.restore })
  await pad(page, 0, 0)
  await page.evaluate(() => { window.controller(1, 1); window.controller(8, 1) })
  await page.waitForSelector('#duck-and-cover:focus')
  const first = latest(duck, await read())
  assert.equal(first.seq, 1)
  assert.equal(first.mute, 1)

  const blocked = await page.context().newPage()
  await blocked.addInitScript(() => {
    Object.defineProperty(window, 'localStorage', {
      get() { throw new DOMException('Unavailable', 'SecurityError') },
    })
  })
  await blocked.goto(url + '?play=monster-garden')
  await ready(blocked)
  await blocked.getByText(/stay untouched/).waitFor()
  await key(blocked, 'z')
  await blocked.waitForFunction(() => window.audible)
  await blocked.goto(url + '?play=sunken-summit')
  await ready(blocked)
  await key(blocked, 'Enter')
  await key(blocked, 'ArrowRight', 250)
  await blocked.getByText(/stay untouched/).waitFor()
  await paused(blocked, false)
  await blocked.close()
}

async function summitClimbs(browser) {
  const page = await browser.newPage()
  await page.addInitScript(instruments)
  const game = games.find(g => g.id === 'sunken-summit')
  const read = () => page.evaluate(k => JSON.parse(localStorage.getItem(k)), saveKey(game))
  const unknown = url + '?play=butter-peak-extra'
  await page.goto(unknown)
  await page.waitForSelector('#gallery')
  assert.equal(page.url(), unknown)
  const previous = 'pixel-arcade/3/butter-peak'
  await page.evaluate(k => localStorage.setItem(k, 'dormant'), previous)
  const canonical = url + '?tag=a&play=sunken-summit&tag=b#top'
  await page.goto(url + '?tag=a&play=butter-peak&tag=b#top')
  assert.equal(page.url(), canonical)
  await ready(page)
  assert.equal(await page.title(), 'Sunken Summit · Dungeon Arcade')
  assert.equal(await page.locator('#back').getAttribute('href'), './#sunken-summit')
  await page.reload()
  await ready(page)
  assert.equal(page.url(), canonical)
  await page.goBack()
  assert.equal(page.url(), unknown)
  const card = page.locator('#sunken-summit')
  assert.equal(await card.locator('strong').textContent(), 'Sunken Summit')
  assert.equal(await card.getAttribute('href'), '?play=sunken-summit')
  await card.click()
  await ready(page)
  assert.equal(await read(), null)
  await key(page, 'Enter')
  await key(page, 'ArrowRight', 250)
  for (const code of ['Escape', 'ArrowDown', 'ArrowDown', 'Space']) await key(page, code)
  assert.equal(await page.locator('#pause').textContent(), 'Select')
  const ruins = await read()
  assert.ok(latest(game, JSON.stringify(ruins)).x > 35)
  await pad(page, 0, 0)
  for (const button of [15, 1, 15, 9, 13, 13, 1, 15, 1, 14]) await tap(page, button)
  const all = await read()
  assert.ok(Object.keys(all).some(k => k.startsWith('frost')))
  assert.ok(Object.keys(all).some(k => k.startsWith('ember')))
  for (const [file, value] of Object.entries(ruins)) assert.equal(all[file], value)
  await page.reload()
  await ready(page)
  assert.deepEqual(await read(), all)
  await resetSave(page, game)
  // LS1 at the third fork with two fireflies and a recorded miss.
  for (const controller of [false, true]) {
    await page.evaluate(k => localStorage.setItem(k, JSON.stringify({
      'summit1.dat': btoa('LS1 1 79 170 3 0 3 0 63336\n'),
    })), saveKey(game))
    await page.reload()
    await ready(page)
    if (controller) {
      await pad(page, 0, 0)
      await tap(page, 1)
      await page.evaluate(() => { window.controller(15, 1); window.controller(0, 1) })
    } else {
      await key(page, 'Enter')
      await page.keyboard.down('ArrowRight')
      await page.keyboard.down('Space')
    }
    await page.waitForFunction(k => Object.values(JSON.parse(localStorage.getItem(k)))
      .some(v => atob(v).split(' ')[4] === '7'), saveKey(game))
    if (!controller) {
      await page.keyboard.up('Space')
      await page.keyboard.up('ArrowRight')
    }
    await page.reload()
    await ready(page)
    assert.equal(latest(game, JSON.stringify(await read())).fireflies, 7)
  }
  assert.equal(await page.evaluate(k => localStorage.getItem(k), previous), 'dormant')
  await page.close()
}

async function summitLockedSave(browser) {
  console.log('Checking Sunken Summit locked-save warning, movement, reload and backup recovery')
  const game = games.find(g => g.id === 'sunken-summit')
  const page = await browser.newPage()
  const read = () => page.evaluate(k => localStorage.getItem(k), saveKey(game))
  const seed = raw => page.evaluate(([k, v]) => localStorage.setItem(k, v), [saveKey(game), raw])
  const reload = async () => {
    await page.reload()
    await ready(page)
    await key(page, 'Enter')
  }
  // Read the actual SAVE FAILED lettering and the hunter's ochre jacket.
  const frame = () => page.evaluate(async () => {
    await new Promise(requestAnimationFrame)
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.canvas.width = 320
    ctx.canvas.height = 240
    ctx.imageSmoothingEnabled = false
    ctx.drawImage(document.querySelector('canvas'), 0, 0, 320, 240)
    const pixels = ctx.getImageData(0, 0, 320, 240).data
    let letters = 0, hunter = -1
    for (let i = 0; i < pixels.length; i += 4) {
      const color = pixels[i] * 65536 + pixels[i + 1] * 256 + pixels[i + 2]
      if (color === 0xff9e82) letters++
      if (color === 0xd59b48) hunter = Math.max(hunter, i / 4 % 320)
    }
    return { letters, hunter }
  })

  await page.goto(url + '?play=' + game.id)
  await ready(page)
  await key(page, 'Enter')
  assert.equal((await frame()).letters, 0)
  assert.equal(await page.locator('#game-title').textContent(), 'Sunken Summit')
  await key(page, 'm') // Keep a valid muted backup from the game itself.
  const good = JSON.parse(await read())
  const damaged = '{"summit1.dat":"AQ=="}'
  await seed(damaged)
  for (let pass = 0; pass < 2; pass++) {
    await reload()
    const start = await frame()
    assert.ok(start.letters > 0, 'missing SAVE FAILED warning')
    await key(page, 'ArrowRight', 330)
    await paused(page, false)
    const moved = await frame()
    assert.ok(start.hunter >= 0 && moved.hunter > start.hunter + 10)
    assert.equal(moved.letters, start.letters)
    assert.equal(await read(), damaged)
    await key(page, 'Escape')
    await key(page, 'ArrowUp')
    await key(page, 'c') // Compare with the title in the explicit Save + Exit dialog.
    await paused(page, true)
    assert.equal((await frame()).letters, start.letters)
    assert.equal(await read(), damaged)
  }
  await seed(JSON.stringify({ 'summit0.dat': 'AQ==', ...good }))
  await reload()
  assert.equal((await frame()).letters, 0)
  await key(page, 'm')
  const restored = latest(game, await read())
  assert.equal(restored.mute, 0)
  assert.equal(restored.seq, 2)

  await page.close()
}

async function summitStorage(browser) {
  console.log('Checking Sunken Summit walking, autosave recovery and explicit exit at real quota')
  const game = games.find(g => g.id === 'sunken-summit')
  for (const exit of [false, true]) {
    const page = await browser.newPage()
    const read = () => page.evaluate(k => localStorage.getItem(k), saveKey(game))
    await page.goto(url + '?play=' + game.id)
    await ready(page)
    await key(page, 'Enter')
    await key(page, 'm') // Keep one good generation. The next needs more space.
    const original = await read()
    await page.evaluate(() => {
      // Fill this disposable origin in progressively smaller chunks.
      for (let size = 8 * 1024 * 1024; size; size >>= 1) {
        try { localStorage.setItem('filler-' + size, 'x'.repeat(size)) }
        catch (e) { if (e.name !== 'QuotaExceededError') throw e }
      }
    })
    await key(page, 'ArrowRight', 330)
    await page.getByText(/Make space/).waitFor()
    await paused(page, false)
    assert.equal(await read(), original)
    if (exit) {
      await key(page, 'Escape')
      await key(page, 'ArrowUp') // Save + Exit
      await key(page, 'c')
      await key(page, 'Escape') // Back from the retry dialog must still be paused.
      await paused(page, true)
      await key(page, 'c') // Choose Save + Exit again.
      await key(page, 'c') // Retry while full.
      await paused(page, true)
      assert.equal(await read(), original)
    }
    await page.evaluate(() => {
      for (const key of Object.keys(localStorage)) if (key.startsWith('filler-')) localStorage.removeItem(key)
    })
    await key(page, 'Space') // Retry should quit only after an explicit exit.
    if (exit) await page.waitForSelector('#sunken-summit:focus')
    else {
      await key(page, 'm') // Save the position reached while full, without moving again.
      await paused(page, false)
      assert.equal(await page.locator('#warning').isVisible(), false)
    }
    const before = latest(game, original)
    const saved = latest(game, await read())
    assert.ok(saved.x > before.x + 10, 'walking stopped at the first missed checkpoint')
    assert.equal(saved.seq, before.seq + 1)
    await page.close()
  }
}

async function resetSave(page, game) {
  const before = await snapshot(page)
  assert.ok(before[saveKey(game)])
  const reset = page.getByRole('button', { name: 'Reset save' })
  let prompt
  page.once('dialog', dialog => {
    prompt = dialog.message()
    return dialog.dismiss()
  })
  await reset.click()
  assert.ok(prompt.includes(game.title))
  assert.match(prompt, /progress and saved settings.*browser/)
  assert.deepEqual(await snapshot(page), before)

  page.once('dialog', dialog => dialog.accept())
  await Promise.all([page.waitForEvent('load'), reset.click()])
  await ready(page)
  delete before[saveKey(game)]
  assert.deepEqual(await snapshot(page), before)
  await page.reload()
  await ready(page)
  assert.deepEqual(await snapshot(page), before)
}

async function rescueStorage(browser) {
  console.log('Checking Pocket Digger legacy isolation, damaged slot and backup')
  const context = await browser.newContext()
  const page = await context.newPage()
  const game = games.find(g => g.id === 'pocket-digger')
  const keyName = saveKey(game)
  const legacy = 'pixel-arcade/1/pocket-digger'
  const original = JSON.stringify({ 'flight-1.sav': 'b2xk' })
  const read = k => page.evaluate(k => localStorage.getItem(k), k)
  const write = (k, v) => page.evaluate(([k, v]) => localStorage.setItem(k, v), [k, v])
  await page.goto(url)
  await write(legacy, original)
  // The first checkpoint fails. The key will be absent again after the other tab resets.
  const stale = await context.newPage()
  await stale.goto(url + '?play=' + game.id)
  await ready(stale)
  await fillStorage(stale)
  await key(stale, 'd')
  await stale.getByText(/Make space/).waitFor()
  await page.bringToFront()
  await page.goto(url + '?play=' + game.id)
  await ready(page)
  await key(page, 'd', 0)
  await key(page, 's', 0)
  await frames(page, 16)
  const slots = JSON.parse(await read(keyName))
  assert.equal(latest(game, JSON.stringify(slots)).progress, 57)
  slots[game.slots[1]] = 'YnJva2Vu'
  await write(keyName, JSON.stringify(slots))
  await page.reload()
  await ready(page)
  await key(page, 'w', 0)
  const restored = JSON.parse(await read(keyName))
  assert.equal(Buffer.from(restored[game.slots[2]], 'base64')[13], 31)
  assert.equal(restored[game.slots[1]], 'YnJva2Vu')
  assert.equal(await page.locator('#warning').isVisible(), false)
  await resetSave(page, game)
  await stale.bringToFront()
  await stale.evaluate(() => {
    Storage.prototype.setItem = window.restore
    dispatchEvent(new Event('blur')) // Pocket Digger retries its dirty checkpoint.
  })
  await frames(stale)
  assert.equal(await read(keyName), null)
  await stale.getByText(/another tab/).waitFor()
  await stale.reload()
  await ready(stale)
  await key(stale, 'd')
  assert.equal(latest(game, await read(keyName)).progress, 44)
  await stale.close()
  await page.bringToFront()
  await write(keyName, '{')
  await page.reload()
  await ready(page)
  await key(page, 'd')
  await page.locator('#warning').waitFor()
  await key(page, 'Escape')
  const start = page.locator('#pause')
  for (const direction of ['ArrowDown', 'ArrowUp']) {
    await key(page, direction)
    await key(page, 'Space')
    assert.equal(await start.textContent(), 'Back')
    await start.click()
    await paused(page, true)
    assert.equal(await start.textContent(), 'Resume')
    if (direction === 'ArrowDown') await key(page, 'ArrowUp') // Return to Resume.
  }
  assert.equal(await read(keyName), '{')
  assert.equal(await read(legacy), original)
  await context.close()
}

async function sproutSpace(browser) {
  const page = await browser.newPage({ viewport: { width: 640, height: 480 } })
  page.setDefaultTimeout(10000)
  const game = games.find(g => g.id === 'sprout-spout')
  const slot = saveKey(game)
  const read = () => page.evaluate(k => localStorage.getItem(k), slot)
  await page.goto(url + '#sprout-spout')
  await page.keyboard.down('Space')
  await ready(page)
  await page.keyboard.down('Space') // Holding gallery Play must not place a pipe.
  await page.keyboard.up('Space')
  await frames(page)
  assert.equal(await read(), null)
  await page.keyboard.down('Space')
  await page.waitForFunction(k => localStorage.getItem(k), slot)
  const pour = await read()
  assert.equal(latest(game, pour).progress, 2)
  await page.waitForFunction(([k, old]) => localStorage.getItem(k) !== old, [slot, pour])
  const bloom = latest(game, await read())
  assert.equal(bloom.bed, 1)
  assert.equal(bloom.progress, 1)
  await page.keyboard.down('Space') // Auto-repeat after the water reaches the pot.
  await frames(page)
  await page.keyboard.up('Space')
  assert.deepEqual(latest(game, await read()), bloom)
  await key(page, 'Space')
  const next = latest(game, await read())
  assert.equal(next.bed, 2)
  assert.equal(next.progress, 0)
  assert.equal(next.seq, bloom.seq + 1)
  assert.equal(await page.evaluate(() => scrollY), 0)

  // Space belongs to a focused browser button, even with the game paused.
  await page.locator('#reset').focus()
  await paused(page, true)
  let message
  page.once('dialog', dialog => {
    message = dialog.message()
    return dialog.dismiss()
  })
  await key(page, 'Space')
  assert.match(message, /^Reset Sprout Spout/)
  await paused(page, true)
  await page.close()
}

async function desktopChecks(browser) {
  console.log('Checking desktop aim, jump, chords, release outside and focus')
  const page = await browser.newPage()
  page.setDefaultTimeout(10000)
  await page.goto(url + '?play=monster-garden')
  await ready(page)
  await letters(page, ['Z', 'KeyW']) // AZERTY shot clears the first wave.
  await page.waitForFunction(k => localStorage.getItem(k), saveKey(games[1]))
  assert.deepEqual(await page.evaluate(() => ['canvas', 'back'].map(id =>
    document.getElementById(id).dispatchEvent(new MouseEvent('contextmenu', { cancelable: true, bubbles: true }))
  )), [false, true])

  // Read the two unobscured aiming dots, then the orange hat above its starting height.
  await page.keyboard.down('w')
  await page.keyboard.down('ArrowUp')
  await page.keyboard.up('w')
  await page.waitForFunction(() => {
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 130, 330, 1, 30, 0, 0, 1, 30)
    const pixels = ctx.getImageData(0, 0, 1, 30).data
    return [0, 14].every(y => pixels[4 * y] === 255)
  })
  await page.keyboard.up('ArrowUp')
  await page.keyboard.down('Space')
  await page.waitForFunction(() => {
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 130, 200, 1, 120, 0, 0, 1, 120)
    const pixels = ctx.getImageData(0, 0, 1, 120).data
    return pixels.some((v, i) => i % 4 === 0 && v === 248 && pixels[i + 1] === 147 && pixels[i + 2] === 54)
  })
  await page.locator('#pause').focus()
  await paused(page, true)
  await page.keyboard.up('Space')
  await click(page, 'right')
  await paused(page, false)

  // Space must pick Map here. Jump/back would simply unpause.
  for (const code of ['Enter', 'ArrowUp', 'ArrowUp', 'Space']) await key(page, code)
  assert.equal(await page.locator('#pause').textContent(), 'Back')
  await key(page, 'Space')
  assert.equal(await page.locator('#pause').textContent(), 'Pause')

  const digger = games.find(g => g.id === 'pocket-digger')
  await page.goto(url + '?play=' + digger.id)
  await ready(page)
  const read = () => page.evaluate(k => localStorage.getItem(k), saveKey(digger))
  // Confirm never digs or points the way.
  await click(page)
  assert.equal(await read(), null)
  await key(page, 'd')
  assert.equal(latest(digger, await read()).progress, 44)
  await page.locator('canvas').hover()
  await page.mouse.down()
  await page.mouse.down({ button: 'right' })
  await paused(page, true)
  await page.mouse.up()
  await page.mouse.move(2, 2)
  await page.mouse.up({ button: 'right' })
  await click(page, 'right')
  await paused(page, false)
  assert.equal(latest(digger, await read()).progress, 44)
  // Hold to restart, then dig away from the bunny until no digs remain.
  await page.locator('canvas').click({ delay: 1200 })
  assert.equal(latest(digger, await read()).progress, 43)
  // The border of the prompt is coral for a loss and mint for a win.
  const prompt = red => page.waitForFunction(red => {
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 320, 51, 1, 1, 0, 0, 1, 1)
    return ctx.getImageData(0, 0, 1, 1).data[0] === red
  }, red)
  for (const code of 'wwwaaaas') await key(page, code)
  await prompt(0xff)
  await page.reload()
  await ready(page)
  await prompt(0xff)
  const lost = latest(digger, await read())
  await key(page, 'd')
  assert.deepEqual(latest(digger, await read()), lost)
  await click(page)
  const again = latest(digger, await read())
  assert.deepEqual(again, { ...lost, seq: lost.seq + 1, progress: 43 })
  await key(page, 'd')
  await key(page, 'd')
  await prompt(0x79)
  assert.equal(latest(digger, await read()).beds, 1)
  await click(page)
  assert.equal(latest(digger, await read()).board, 1)
  await page.reload()
  await ready(page)
  assert.equal(latest(digger, await read()).board, 1)

  await page.goto(url + '?play=tiny-dungeon')
  await ready(page)
  assert.equal(await page.locator('#controls kbd').getByText('Shift', { exact: true }).count(), 1)
  // Holding Resume must leave the vines (and gold tutorial border) intact.
  await key(page, 'Enter')
  await paused(page, true)
  await page.keyboard.down('Space')
  await paused(page, false)
  await page.keyboard.down('Space')
  await frames(page, 10)
  await page.keyboard.up('Space')
  await page.waitForFunction(() => {
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 48, 300, 1, 1, 0, 0, 1, 1)
    return ctx.getImageData(0, 0, 1, 1).data[1] === 207
  })
  // The right edge of the dash meter turns purple until the dash recharges.
  const dashMeter = full => page.waitForFunction(full => {
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 172, 34, 1, 1, 0, 0, 1, 1)
    return ctx.getImageData(0, 0, 1, 1).data[1] === (full ? 247 : 71)
  }, full)
  for (const [move, dash] of [['a', 'ShiftLeft'], ['d', 'ShiftRight'], ['a', 'x']]) {
    await page.keyboard.down(move)
    await frames(page)
    await page.keyboard.press(dash)
    await dashMeter(false)
    await page.keyboard.up(move)
    await dashMeter(true)
  }
  await key(page, 'Enter')
  await paused(page, true)
  for (const modifier of ['Control', 'Alt', 'Meta']) {
    for (const action of ['ShiftRight', 'x', 'z']) {
      await key(page, modifier + '+' + action)
      await paused(page, true)
    }
  }
  await key(page, 'ShiftRight')
  await paused(page, false)
  await page.close()
}

async function controllerChecks(page) {
  console.log('Checking focus, held inputs, layout, swaps and in-game exit')
  await page.goto(url + '?play=sprout-spout')
  await ready(page)
  await pad(page, 0, 0, 'Nintendo Switch Pro Controller')
  await tap(page, 9)
  await paused(page, true)
  // The upper-left pixel of the paused select glyph is clear in A and inked in Z.
  const inked = () => page.evaluate(async () => {
    await new Promise(requestAnimationFrame)
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 181, 385, 1, 1, 0, 0, 1, 1)
    return ctx.getImageData(0, 0, 1, 1).data[0] < 100
  })
  assert.equal(await inked(), false)
  await pad(page, -1)
  assert.equal(await inked(), true)
  await key(page, 'z')
  await paused(page, false)

  await page.goto(url + '?play=tiny-dungeon')
  await ready(page)
  await pad(page, 0, 0, 'Nintendo Switch Pro Controller')
  await tap(page, 9)
  await paused(page, true)
  const first = page.locator('.cluster .lit').first()
  assert.equal(await first.textContent(), 'B')
  await tap(page, 13)
  await tap(page, 13)
  await tap(page, 0)
  assert.equal(await first.textContent(), 'A')
  await page.reload()
  await ready(page)
  await pad(page, 0, 0, 'Nintendo Switch Pro Controller')
  await tap(page, 9)
  assert.equal(await first.textContent(), 'A')
  await tap(page, 1)
  await paused(page, false)
  await pad(page, -1)
  await paused(page, true)
  await pad(page, 0, 0, 'Unmarked standard controller')
  await tap(page, 9)
  assert.equal(await first.textContent(), ' ')
  assert.match(await page.locator('#controls dt').nth(1).textContent(), /Right/)
  await paused(page, false)
  await page.keyboard.press('Shift+Tab')
  // WebKit can skip buttons in Tab order depending on system settings.
  await page.locator('#pause').focus()
  await paused(page, true)
  await page.keyboard.press('Enter')
  await paused(page, false)
  for (const disconnect of [false, true]) {
    // Replace a held pad before the next poll, first with a different ID,
    // then with the same model and an explicit disconnect at the same index.
    await pad(page, 16, -.9)
    await page.evaluate(disconnect => {
      if (disconnect) {
        const event = new Event('gamepaddisconnected')
        Object.defineProperty(event, 'gamepad', { value: navigator.getGamepads()[0] })
        dispatchEvent(event)
      }
      window.controller(-1)
      window.controller(9, 1, 'Xbox Wireless Controller')
    }, disconnect)
    await paused(page, true)
    await frames(page)
    assert.equal(await page.locator('#controls-title').textContent(), 'Keyboard + mouse')
    await pad(page, 9, 0)
    await paused(page, true)
    assert.equal(await first.textContent(), 'B') // swapped Xbox
    await tap(page, 9)
    await paused(page, false)
  }

  await page.goto(url + '?play=duck-and-cover')
  await ready(page)
  await key(page, 'ArrowUp')
  assert.equal(await page.locator('#controls dd').last().textContent(), 'Select')
  await page.getByRole('button', { name: 'Select', exact: true }).click()
  await page.waitForSelector('#duck-and-cover:focus')
}

async function duckHealth(page) {
  console.log('Checking two hearts, kicked and stationary fuses, then own egg damage')
  const check = state => page.waitForFunction(state => {
    const ctx = document.createElement('canvas').getContext('2d')
    ctx.drawImage(document.querySelector('canvas'), 0, 0, 160, 112, 0, 0, 160, 112)
    const pixels = ctx.getImageData(0, 0, 160, 112).data
    const color = (x, y) => {
      const i = (y * 320 + x * 2) * 4
      return pixels[i] * 65536 + pixels[i + 1] * 256 + pixels[i + 2]
    }
    const hearts = [10, 20, 30, 40, 50].filter(x => color(x, 6) >= 0xb00000).length
    if (state === 'ready') return hearts === 2
    // The gold fuse starts at x=65 under the egg two tiles from spawn.
    // The blast also reaches this tile without a kick, but has no fuse.
    const moved = color(64, 54) === 0x14162f && color(65, 54) === 0xffdf55 && color(65, 55) === 0x14162f
    if (state === 'kick') {
      if (hearts === 1) throw Error('Damage before the egg moved')
      return hearts === 2 && moved
    }
    if (state === 'stay' && moved) throw Error('Detected a kicked egg without a kick')
    return hearts === 1 && color(56, 6) === 0xff5860 && color(6, 11) === 0x6cf5bc
  }, state)
  for (let mode = 0; mode < 4; mode++) {
    await page.goto(url + '?play=duck-and-cover')
    await ready(page)
    for (let i = 0; i < mode; i++) await key(page, 'ArrowDown')
    await key(page, 'z')
    await check('ready')
    await key(page, 'z')
    if (mode === 0) await click(page, 'right')
    if (mode === 1) await key(page, 'x')
    if (mode < 2) await check('kick')
    await check(mode < 2 ? 'hit' : 'stay')
  }
}

async function tinyDawn(page) {
  // A retired camp checkpoint with a different trail highlighted.
  const game = games.find(g => g.id === 'tiny-dungeon')
  const body = Buffer.from('TD1 9 4 6 24 3 2 3 0 17 9 0 1 5 0 1')
  const check = body.reduce((sum, b) => (sum * 131 + b) % 2147483647, 7)
  const data = Buffer.from(body + '#' + check + '\n').toString('base64')
  await page.evaluate(([key, data]) => localStorage.setItem(key, JSON.stringify({ 'trail1.dat': data })),
    [saveKey(game), data])
  await page.goto(url + '?play=tiny-dungeon')
  await ready(page)
  const read = async () => latest(game, await page.evaluate(k => localStorage.getItem(k), saveKey(game)))
  await key(page, 'm')
  assert.deepEqual(await read(), { seq: 10, progress: 6, mute: 1 })
  await page.reload()
  await ready(page)
  await key(page, 'z', 400)
  await key(page, 'z') // Cancel is selected.
  assert.equal((await read()).seq, 10)
  await key(page, 'z')
  await key(page, 'ArrowDown')
  await key(page, 'z')
  assert.deepEqual(await read(), { seq: 11, progress: 1, mute: 1 })
  await resetSave(page, game)
}

async function monsterScreen(page, fields) {
  const checksumOffset = fields.length * 4
  const record = Buffer.alloc(checksumOffset + 4)
  fields.forEach((value, i) => record.writeUInt32LE(value, i * 4))
  const check = record.subarray(0, checksumOffset).reduce((sum, b) => (sum * 33 + b) >>> 0, 1)
  record.writeUInt32LE(check, checksumOffset)
  await page.evaluate(([key, data]) => localStorage.setItem(key, JSON.stringify({ 'sprout1.sav': data })),
    [saveKey(games[1]), record.toString('base64')])
  await page.goto(url + '?play=monster-garden')
  await ready(page)
}

async function monsterFinish(page) {
  const pause = page.locator('#pause')
  const read = () => page.evaluate(k => localStorage.getItem(k), saveKey(games[1]))
  async function jumpTaps(hz) {
    const before = await read()
    for (let i = 0; i < 6; i++) {
      await page.keyboard.press('Space')
      await page.waitForTimeout(1000 / hz)
    }
    assert.equal(await read(), before, 'jump taps changed the checkpoint')
  }

  // Version 2 checkpoint after the first plot. A burst outlasts the initial guard.
  await monsterScreen(page, [2, 1, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0, 2])
  await jumpTaps(4)
  await page.keyboard.down('Space')
  await page.waitForTimeout(550)
  await page.keyboard.down('Space') // Repeat after a long hold is still not a pick.
  await page.keyboard.up('Space')
  await frames(page)
  assert.ok(await pause.isDisabled())
  await key(page, 'ArrowRight')
  await key(page, 'Space') // Navigation makes the next deliberate press immediate.
  assert.equal(await pause.textContent(), 'Pause')
  const saved = Buffer.from(JSON.parse(await read())['sprout0.sav'], 'base64')
  assert.equal(saved.readUInt32LE(28), 5, 'right card grants Shell')

  // Sixth wave of the final plot. Neither the ending nor its map can be skipped.
  await monsterScreen(page, [2, 1, 63, 5, 63, 0, 0, 0, 0, 0, 0, 0, 1])
  await jumpTaps(6)
  assert.equal(await pause.textContent(), 'Exit')
  await page.waitForTimeout(550)
  await key(page, 'Space')
  await jumpTaps(5)
  assert.equal(await pause.textContent(), 'Back')
  await key(page, 'x')
  assert.equal(await page.locator('#pause').textContent(), 'Exit')
  await pad(page, 0, 0)
  assert.equal(await page.locator('#controls dt').last().textContent(), 'Start / +')
  assert.equal(await page.locator('#controls dd').last().textContent(), 'Exit')
  let navigations = 0
  await page.route(url, async route => {
    navigations++
    // Let several more FINISH ticks run before the gallery loads.
    await new Promise(resolve => setTimeout(resolve, 200))
    await route.continue()
  })
  await page.locator('#pause').click()
  await page.waitForSelector('#monster-garden:focus')
  assert.equal(navigations, 1)
}

// Drive the real host and SDL inputs, then read the rotating checkpoints.
async function siltwakeMaterials(page) {
  const game = games.find(game => game.id === 'siltwake')
  const name = saveKey(game)
  const latest = async () => newestSiltwakeSlot(JSON.parse(await page.evaluate(k => localStorage.getItem(k), name))).buffer
  assert.ok(await page.locator('#controls').isVisible())
  assert.deepEqual(await page.locator('#controls .lit').allTextContents(), ['A', 'B', 'Y', 'X'])
  assert.deepEqual(await page.locator('#controls dd').allTextContents(),
    ['Move / aim', 'Mine / switch / confirm', 'Boost / back', 'Spray', 'Tap to cycle. Hold, aim, release.', 'Aim in place', 'Build'])
  assert.deepEqual(await page.locator('#controls kbd').allTextContents(), ['R1', 'Select'])
  assert.ok(await page.locator('#tip').isHidden())
  let touchGuide
  const deck = await latest()
  await page.locator('#face [data-pad="1"]').tap()
  await frames(page, 90)
  await page.locator('#pause').tap()
  await paused(page, true)
  assert.ok((await latest()).readUInt32LE(16) < deck.readUInt32LE(16), 'A launches the ship')
  await page.locator('#pause').tap()
  await paused(page, false)
  await caveShelf(page)
  let startX = (await latest()).readUInt32LE(16)
  const checkpoint = async () => {
    await page.locator('#pause').tap()
    await paused(page, true)
    // The first touch pause establishes the face and shoulder glyphs. A
    // touch pause after a controller action must immediately restore them.
    // Read before WebGL swaps the back buffer. Two blank frames also compare equal.
    const guide = await (await page.waitForFunction(() => {
      const ctx = document.createElement('canvas').getContext('2d')
      ctx.drawImage(document.querySelector('canvas'), 330, 82, 84, 300, 0, 0, 42, 150)
      const pixels = ctx.getImageData(0, 0, 42, 150)
      return new Set(new Uint32Array(pixels.data.buffer)).size >= 3 && ctx.canvas.toDataURL()
    })).jsonValue()
    touchGuide ??= guide
    assert.ok(guide === touchGuide, 'touch pause must restore the handheld glyphs')
    const b = await latest()
    assert.equal(b.readUInt32LE(16), startX, 'aim should not walk')
    await page.locator('#pause').tap()
    await paused(page, false)
    await frames(page)
    return selection(b)
  }
  const touch = async index => {
    await page.locator('[data-pad="' + index + '"]').tap()
    await frames(page)
  }
  assert.equal(await checkpoint(), water)
  await key(page, 'x', 500)
  assert.equal(await checkpoint(), water, 'neutral hold keeps the current tool')
  for (const material of [earth, oil, sand, frost, gas, fire, lava, water]) {
    await key(page, 'x')
    assert.equal(await checkpoint(), material)
  }
  await touch(3)
  assert.equal(await checkpoint(), earth)
  await page.reload()
  await ready(page)
  assert.equal(await checkpoint(), earth)
  const rockCount = async () => runsOf({ buffer: await latest() }, 3).reduce((sum, [, n]) => sum + n, 0)
  const before = await rockCount()
  await touch(2)
  await frames(page, 24)
  assert.equal(await checkpoint(), earth)
  const built = await rockCount()
  assert.ok(built > before, 'touch Y builds against the starting wall')
  await key(page, 'y', 350)
  assert.equal(await checkpoint(), earth)
  assert.ok(await rockCount() > built, 'held keyboard Y extends the wall')
  await key(page, 'v')
  assert.equal(await checkpoint(), earth)
  await letters(page, ['x', 'KeyX'], ['x', 'KeyX'])
  assert.equal(await checkpoint(), sand)
  for (const [dx, dy, tool] of wheel) {
    await page.keyboard.down('x')
    await page.waitForTimeout(420)
    const keys = [dx && (dx < 0 ? 'ArrowLeft' : 'ArrowRight'), dy && (dy < 0 ? 'ArrowUp' : 'ArrowDown')].filter(Boolean)
    for (const key of keys) await page.keyboard.down(key)
    await frames(page)
    for (const key of keys) await page.keyboard.up(key)
    await frames(page)
    await page.keyboard.up('x')
    await frames(page)
    assert.equal(await checkpoint(), tool, 'keyboard wheel')
  }
  await pad(page, 5, 0)
  await pad(page, 5, 1)
  assert.equal(await page.locator('#controls kbd').first().textContent(), 'RB')
  await tap(page, 15)
  await pad(page, 5, 0)
  assert.deepEqual(await page.locator('#controls .lit').allTextContents(), ['B', 'A', 'X', 'Y'])
  for (const [dx, dy, tool] of wheel) {
    await pad(page, 3, 1)
    await page.waitForTimeout(420)
    await pad(page, 16, dx)
    await pad(page, 17, dy)
    await pad(page, 17, dy * .36)
    await pad(page, 16, 0)
    await pad(page, 17, 0)
    await pad(page, 3, 0)
    assert.equal(await checkpoint(), tool, 'controller wheel')
  }
  // Hold the simulation clock still while the arcade polls the real input
  // path. Both the turn and the return to neutral must precede one tick.
  for (const [x, y, nextX, nextY, polls, tool] of [
    [.70, -.73, -.34, -.64, 4, lava], // Extra polls must not age a partial release.
    [0, -1, 1, 0, 1, water], // Up to Right without a sampled diagonal.
  ]) {
    await pad(page, 3, 1)
    await page.waitForTimeout(420)
    await pad(page, 16, x)
    await pad(page, 17, y)
    await page.evaluate(async ([dx, dy, count]) => {
      const now = performance.now()
      performance.now = () => now
      try {
        await new Promise(requestAnimationFrame)
        window.controller(16, dx)
        window.controller(17, dy)
        for (let i = 0; i < count; i++) await new Promise(requestAnimationFrame)
        window.controller(16, 0)
        window.controller(17, 0)
        await new Promise(requestAnimationFrame)
      } finally {
        delete performance.now
      }
    }, [nextX, nextY, polls])
    await frames(page)
    await pad(page, 3, 0)
    assert.equal(await checkpoint(), tool, 'last deliberate stick direction')
  }
  await tap(page, 3)
  assert.equal(await checkpoint(), earth)
  await tap(page, 2)
  assert.equal(await checkpoint(), earth)
  if (page.context().browser().browserType().name() === 'chromium') {
    const session = await page.context().newCDPSession(page)
    const b = await page.locator('#face [data-pad="3"]').boundingBox()
    const point = { x: b.x + b.width / 2, y: b.y + b.height / 2 }
    const finger = (type, ...touchPoints) => session.send('Input.dispatchTouchEvent', { type, touchPoints })
    // Drag before the wheel opens. A short swipe cycles, a hold selects.
    const right = { x: point.x + 22, y: point.y }
    await finger('touchStart', point)
    await finger('touchMove', right)
    await frames(page, 3)
    await finger('touchEnd')
    assert.equal(await checkpoint(), oil)
    await finger('touchStart', point)
    await finger('touchMove', right)
    await page.waitForTimeout(420)
    await finger('touchEnd')
    assert.equal(await checkpoint(), water)
    for (const [dx, dy, tool] of wheel) {
      await finger('touchStart', point)
      await page.waitForTimeout(420)
      await finger('touchMove', { x: point.x + dx * 22, y: point.y + dy * 22 })
      await frames(page)
      await finger('touchEnd')
      assert.equal(await checkpoint(), tool)
    }
    // Select Gas, then choose Water and center before lifting.
    await finger('touchStart', point)
    await page.waitForTimeout(420)
    await finger('touchMove', { x: point.x - 22, y: point.y - 22 })
    await frames(page)
    await finger('touchEnd')
    await finger('touchStart', point)
    await page.waitForTimeout(420)
    await finger('touchMove', right)
    await frames(page)
    await finger('touchMove', point)
    await finger('touchEnd')
    assert.equal(await checkpoint(), water, 'centering before release keeps the highlighted tool')
    const spray = await page.locator('#face [data-pad="2"]').boundingBox()
    await finger('touchStart', point)
    await page.waitForTimeout(420)
    await finger('touchStart', point, { x: spray.x + spray.width / 2, y: spray.y + spray.height / 2 })
    await frames(page)
    await finger('touchEnd')
    assert.equal(await checkpoint(), water, 'Y on the open wheel must not change materials')
    await session.detach()
    await touch(3)
    await page.reload()
    await ready(page)
    assert.equal(await checkpoint(), earth)
  }
  page.once('dialog', dialog => dialog.accept())
  await Promise.all([page.waitForEvent('load'), page.locator('#reset').tap()])
  await ready(page)
  assert.equal((await latest()).readUInt32LE(28), water)

  await caveShelf(page)
  startX = (await latest()).readUInt32LE(16) // Reset generates a new landing.
  // Each test starts with Stone after reload. The wheel and splitter need another
  // square of clearance. Build confirms never operate an existing device.
  for (let kind = 0; kind < 11; kind++) {
    await touch(8)
    assert.deepEqual(await page.locator('#controls dd').allTextContents(),
      ['Move cursor', 'Place', 'Remove', 'Previous piece', 'Next piece', 'Play'])
    if (kind === 3 || kind === 9) await touch(15)
    for (let i = 0; i < kind; i++) await touch(5)
    await touch(1)
    await key(page, 'Space')
    await touch(8)
    const b = await latest()
    assert.equal(devices(b), 1)
    assert.equal(b.at(-12), kind)
    assert.equal(b.at(-11), 0)
    await page.reload()
    await ready(page)
    const interactive = [2, 4, 5, 6, 8, 9].includes(kind)
    await key(page, 'Space', interactive ? 400 : 0)
    assert.equal(await checkpoint(), water)
    if (interactive) {
      assert.equal((await latest()).at(-11), 1)
      await page.reload()
      await ready(page)
      await pad(page, 8, 0)
      await tap(page, 8)
      await tap(page, 1)
      await tap(page, 8)
      assert.equal((await latest()).at(-11), 1)
    } else assert.equal(devices((await latest())), 0)
    await touch(8)
    if (kind === 3 || kind === 9) await touch(15)
    for (let i = 0; i < kind; i++) await touch(5)
    await touch(1)
    if (kind === 3 || kind === 9) await touch(14)
    if (kind === 2) await tap(page, 0)
    else await touch(0)
    await touch(8)
    assert.equal(devices((await latest())), 0)
    await page.reload()
    await ready(page)
  }
  // Route the actual spout through a splitter into two stacked buckets.
  // Read their live levels from rotating saves while the diver stays home.
  await touch(8)
  for (let i = 0; i < 3; i++) await touch(4)
  await touch(15) // Leave room for the left wing.
  await touch(1) // Both
  await touch(12)
  for (let i = 0; i < 5; i++) await touch(4)
  await touch(1) // Water
  await touch(14) // Put the stack under the left outlet.
  await touch(13)
  await touch(13)
  for (let i = 0; i < 6; i++) await touch(5)
  await touch(1)
  await touch(13)
  await touch(1)
  await touch(8)
  const levels = new Set()
  await pad(page, 1, 0) // The host requires neutral after reconnect.
  for (const direction of [0, 1, 2, 0]) {
    if (levels.size) await tap(page, 1)
    await frames(page, 30)
    await checkpoint()
    const b = await latest()
    assert.equal(devices(b), 4)
    assert.deepEqual([-36, -28, -20, -12].map(i => b.at(i)), [9, 4, 10, 10])
    assert.equal(b.at(-35), direction)
    levels.add(b.at(-19) + 32 * b.at(-11))
  }
  assert.ok(levels.size > 1, 'bucket levels must change')
  await page.reload()
  await ready(page)
  await key(page, 'g')
  for (const code of ['z', 'ArrowUp', 'ArrowRight', 'z', 'ArrowLeft', 'ArrowDown', 'ArrowDown', 'z', 'ArrowDown', 'z']) await key(page, code)
  await key(page, 'g')
  assert.equal(devices((await latest())), 0)
  await page.reload()
  await ready(page)
  assert.equal(devices((await latest())), 0)
  // Start the two Dirt cuts on an intact shelf, away from the previous
  // stack's runoff. Reopening Build snaps the cursor to the diver.
  page.once('dialog', dialog => dialog.accept())
  await Promise.all([page.waitForEvent('load'), page.locator('#reset').tap()])
  await ready(page)
  await caveShelf(page)
  startX = (await latest()).readUInt32LE(16)
  // The down-left square overlaps the end of the brass pad.
  await key(page, 'g')
  await key(page, 'l')
  await touch(14)
  await touch(14)
  await touch(13)
  await touch(1)
  await touch(8)
  const bank = await latest()
  assert.ok(runsOf({ buffer: bank }, earth, true))
  await touch(8)
  await touch(14)
  await touch(14)
  await touch(13)
  await key(page, 'z')
  await touch(8)
  assert.ok(!runsOf({ buffer: await latest() }, earth, true))
  await page.reload()
  await ready(page)
  // The starting rock shelf begins directly below the diver's feet.
  await touch(8)
  await touch(14)
  await touch(13)
  await touch(4)
  await touch(1)
  await touch(8)
  const dirt = await latest()
  assert.ok(runsOf({ buffer: dirt }, earth, true))
  await page.reload()
  await ready(page)
  await key(page, 'ArrowDown')
  await key(page, 'Space', 0)
  await checkpoint()
  assert.ok((await latest()).readUInt32LE(20) > dirt.readUInt32LE(20), 'normal downward swing cuts Dirt')
}

async function siltwakeArrows(page) {
  await page.locator('#dpad [data-pad="15"]').tap()
  await frames(page)
  await paused(page, false)
  await page.evaluate(() => {
    scrollTo(0, 40)
    window.arrowEvents = []
    const pad = document.querySelector('#dpad')
    pad.addEventListener('pointerdown', event => {
      // Simulate focus loss despite cancellation, including after capture ends.
      window.arrowEvents.push(event.defaultPrevented)
      document.querySelector('canvas').blur()
      pad.addEventListener('pointerup', () => {
        event.target.focus()
        event.target.click()
      }, { once: true })
    })
    document.querySelector('#touch').addEventListener('click', event => {
      if (!event.defaultPrevented) window.arrowEvents.push('click')
    })
  })
  const scroll = await page.evaluate(() => scrollY)
  assert.ok(scroll > 0)
  for (const key of [15, 15, 15, 14, 12, 13]) {
    await page.locator('#dpad [data-pad="' + key + '"]').tap()
    await frames(page)
    assert.equal(await page.locator('#pause').getAttribute('aria-pressed'), 'false')
    assert.equal(await page.locator('canvas:focus').count(), 1)
    assert.equal(await page.locator('#touch .held').count(), 0)
    assert.equal(await page.evaluate(() => scrollY), scroll)
  }
  assert.deepEqual(await page.evaluate(() => window.arrowEvents), Array(6).fill(true))
  await page.evaluate(() => {
    scrollTo(0, 0)
    document.querySelector('#dpad').addEventListener('pointerdown', () => {
      window.dispatchEvent(new Event('pagehide'))
    }, { once: true })
  })
  await page.locator('#dpad [data-pad="15"]').tap()
  await paused(page, true)
  assert.equal(await page.locator('#touch .held').count(), 0)
  await page.locator('#pause').tap()
  await paused(page, false)
}

async function touchChecks(browser) {
  console.log('Checking touch and landscape')
  const page = await browser.newPage({ viewport: { width: 393, height: 680 }, hasTouch: true })
  page.setDefaultTimeout(10000)
  await page.addInitScript(instruments)
  await page.goto(url + '?play=siltwake')
  await ready(page)
  await siltwakeLayout(page)
  await siltwakeMaterials(page)
  // With the guide in Pause, use a short portrait viewport to exercise scrolling.
  await page.setViewportSize({ width: 393, height: 565 })
  await siltwakeArrows(page)
  await page.setViewportSize({ width: 393, height: 680 })
  assert.deepEqual(await page.locator('#face button:visible').allTextContents(), ['X', 'Y', 'A', 'B', 'R1', 'L1', 'Select'])
  await page.locator('#face [data-pad="1"]').tap()
  await frames(page)
  await page.locator('#pause').tap()
  await paused(page, true)
  await page.locator('#dpad [data-pad="13"]').tap()
  await frames(page)
  await page.locator('#face [data-pad="1"]').tap()
  await paused(page, false)
  await page.locator('#face [data-pad="2"]').tap()
  await frames(page)
  await paused(page, false)
  // Missed taps inside and just outside the pad must leave the game focused.
  for (const gap of ['#face', '#touch', '#game-title']) await page.locator(gap).tap()
  const boxBelow = await page.locator('#touch').boundingBox()
  await page.touchscreen.tap(boxBelow.x + boxBelow.width / 2, boxBelow.y + boxBelow.height + 12)
  await ready(page)
  await paused(page, false)
  await page.locator('#pause').tap()
  await paused(page, true)
  await page.locator('#face').tap()
  await frames(page)
  await paused(page, true)
  await page.locator('#pause').tap()
  await paused(page, false)

  await page.goto(url + '?play=duck-and-cover')
  await ready(page)
  assert.equal(await page.locator('#controls-title').textContent(), 'Touch controls')
  assert.deepEqual(await page.locator('#face button:visible').allTextContents(), ['X', 'B', 'A'])
  await page.locator('[data-pad="1"]').tap()
  await page.getByRole('button', { name: 'Pause', exact: true }).waitFor()
  await page.locator('[data-pad="15"]').tap()
  await page.locator('#pause').tap()
  await paused(page, true)
  for (const [w, h] of [[320, 568], [390, 844], [768, 1024], [1024, 1366], [820, 1180]]) {
    for (const [width, height] of [[w, h], [h, w]]) {
      await page.setViewportSize({ width, height })
      await frames(page)
      assert.ok(await page.evaluate(() => {
        const rect = document.getElementById('canvas').getBoundingClientRect()
        const buttons = [...document.querySelectorAll('[data-pad]:not([hidden])')]
        return rect.bottom <= innerHeight && buttons.length === 7 && buttons.every(button => {
          const b = button.getBoundingClientRect()
          return b.left >= 0 && b.top >= 0 && b.bottom <= innerHeight && b.right <= innerWidth &&
            (b.right <= rect.left || b.left >= rect.right || b.top >= rect.bottom) &&
            document.elementFromPoint(b.x + b.width / 2, b.y + b.height / 2) === button
        })
      }), 'unreachable touch button at ' + width + '×' + height)
    }
  }
  await page.locator('#pause').tap()
  await paused(page, false)
  const box = await page.locator('#dpad').boundingBox()
  const point = (x, y) => [box.x + box.width * (.5 + x / 3), box.y + box.height * (.5 + y / 3)]
  const held = () => page.locator('#touch .held').evaluateAll(nodes => nodes.map(n => +n.dataset.pad).sort((a,b) => a-b))
  await page.mouse.move(...point(0, 0))
  await page.mouse.down()
  for (const [x, y, keys] of [[0, -1, [12]], [1, -1, [12, 15]], [1, 0, [15]], [1, 1, [13, 15]],
    [0, 1, [13]], [-1, 1, [13, 14]], [-1, 0, [14]], [-1, -1, [12, 14]], [0, 0, []]]) {
    await page.mouse.move(...point(x, y))
    assert.deepEqual(await held(), keys)
  }
  await page.mouse.move(...point(0, 1))
  await page.mouse.up()
  assert.deepEqual(await held(), [])
  if (browser.browserType() === chromium) {
    const cdp = await page.context().newCDPSession(page)
    const contacts = []
    for (const key of [15, 1, 2]) {
      const b = await page.locator('[data-pad="' + key + '"]').boundingBox()
      contacts.push({ id: key, x: b.x + b.width / 2, y: b.y + b.height / 2 })
      await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: contacts })
    }
    assert.deepEqual(await held(), [1, 2, 15])
    await cdp.send('Input.dispatchTouchEvent', { type: 'touchCancel', touchPoints: [] })
    assert.deepEqual(await held(), [])
    await cdp.detach()
  }
  await page.goto(url + '?play=tiny-dungeon')
  await ready(page)
  assert.equal(await page.locator('#controls-title').textContent(), 'Touch controls')
  await page.locator('#pause').tap()
  await paused(page, true)
  await page.locator('[data-pad="1"]').tap()
  await paused(page, false)
  const digger = games.find(g => g.id === 'pocket-digger')
  await page.goto(url + '?play=' + digger.id)
  await ready(page)
  await page.locator('[data-pad="15"]').tap()
  await frames(page)
  const raw = await page.evaluate(k => localStorage.getItem(k), saveKey(digger))
  assert.equal(latest(digger, raw).progress, 44)
  await page.locator('#pause').tap()
  await paused(page, true)
  // The upper-left corner sends Up and Left together. One move selects Save and Exit.
  await page.touchscreen.tap(...point(-1, -1))
  await page.locator('[data-pad="0"]').tap()
  await page.waitForSelector('#pocket-digger:focus')
  for (const game of games.filter(game => game.engine === 'godot')) {
    await page.goto(url + '?play=' + game.id)
    await ready(page)
    assert.deepEqual(await page.locator('#face button:visible').allTextContents(), ['A', 'B'])
    if (game.id === 'cairn-key') {
      await classCard(page, 0)
      await page.locator('[data-pad="1"]').tap()
      await frames(page)
    }
    await page.locator('[data-pad="0"]').tap()
    await paused(page, false)
    await page.locator('#pause').tap()
    await paused(page, true)
    await page.locator('[data-pad="1"]').tap()
    await paused(page, false)
    await page.locator('canvas').blur()
    await paused(page, true)
  }
  await page.close()
}

for (const name of engines) {
  const browser = await ({ chromium, firefox, webkit })[name].launch({ headless: true, args: name === 'chromium' ? ['--mute-audio'] : [] })
  console.log(name, browser.version())
  try {
    const context = await browser.newContext()
    context.setDefaultTimeout(10000)
    await context.addInitScript(instruments)
    const page = await context.newPage()
    const errors = []
    page.on('pageerror', e => errors.push(e.message))
    page.on('console', m => { if (m.type() === 'error') errors.push(m.text().slice(0, 150)) })
    page.on('request', request => {
      if (!request.url().startsWith(url)) errors.push('Off-site request')
      const asset = new URL(request.url()).pathname.slice(1)
      if (!asset.startsWith('godot.') && !asset.endsWith('.pck')) return
      const id = new URL(page.url()).searchParams.get('play')
      const selected = games.find(game => game.id === id)
      if (selected?.engine !== 'godot') errors.push('Unexpected Godot download')
      if (asset.endsWith('.pck') && asset !== id + '.pck') errors.push('Unexpected Godot pack')
    })
    await gallery(page)
    await page.evaluate(() => {
      localStorage.setItem('pixel-arcade/1/siltwake', 'dormant')
      localStorage.setItem('pixel-arcade/2/siltwake', 'dormant')
      localStorage.setItem('pixel-arcade/7/siltwake', 'dormant')
      localStorage.setItem('pixel-arcade/9/siltwake', 'dormant')
      localStorage.setItem('pixel-arcade/10/siltwake', 'dormant')
      localStorage.setItem('pixel-arcade/11/siltwake', 'dormant')
      localStorage.setItem('pixel-arcade/12/siltwake', 'dormant')
    })
    const checkpoints = new Map()
    for (const game of games) {
      console.log('Playing', game.title)
      const before = await snapshot(page)
      await play(page, game)
      const after = await snapshot(page)
      if (game.slots) delete after[saveKey(game)]
      assert.ok(isDeepStrictEqual(before, after), game.title + ' changed another game’s save')
      if (game.engine === 'godot') {
        for (const [title, saved] of checkpoints) {
          assert.deepEqual(await godotSaves(page, title), saved, game.title + ' changed ' + title)
        }
        if (game.id === 'quiver-deep') {
          const saved = await godotSaves(page, game.title)
          assert.ok(saved.length, game.title + ' missing checkpoint')
          checkpoints.set(game.title, saved)
        }
      }
      assert.deepEqual(errors, [])
    }
    await controllerChecks(page)
    await duckHealth(page)
    await protection(page)
    await tinyDawn(page)
    await monsterFinish(page)
    assert.deepEqual(errors, [])
    await context.close()
    await galleryLaunches(browser)
    await godotTabs(browser)
    for (const game of games) if (game.engine === 'godot') await godotBlockedStorage(browser, game.id)
    await rescueStorage(browser)
    await sproutSpace(browser)
    await desktopChecks(browser)
    await summitClimbs(browser)
    await summitLockedSave(browser)
    await summitStorage(browser)
    const desktop = await browser.newPage()
    await desktop.addInitScript(instruments)
    await siltwakeDesktop(desktop)
    await desktop.close()
    await touchChecks(browser)
  } finally {
    await browser.close()
  }
}
