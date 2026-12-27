// Dev-only replay against the built arcade. The route file is produced by
// the independent search of the unpacked handheld cartridge.
import assert from 'node:assert/strict'
import { readFileSync, writeFileSync } from 'node:fs'
import { chromium } from 'playwright'

const [, , url, proof] = process.argv
const routes = readFileSync(proof + '/routes', 'utf8').trim().split('\n')
assert.equal(routes.length, 20)
const browser = await chromium.launch({ args: ['--mute-audio'] })
try {
  const page = await browser.newPage()
  const errors = []
  page.on('pageerror', e => errors.push(e.message))
  page.on('console', m => { if (m.type() === 'error') errors.push(m.text()) })
  const served = page.waitForResponse(url + 'crate-quay.love')
  await page.goto(url + '?play=crate-quay')
  assert.deepEqual(await (await served).body(), readFileSync(proof + '/crate-quay.love'))
  const ready = () => page.waitForSelector('canvas.ready + #cover[hidden]', { state: 'attached', timeout: 8000 })
  await ready()
  async function frame(name, expected) {
    // A burst of solved inputs can commit several steps ahead of the renderer.
    await page.waitForTimeout(600)
    assert.equal(await page.locator('#cover').isVisible(), false)
    const { png, filled } = await page.evaluate(() => new Promise(resolve => requestAnimationFrame(() => {
      const c = document.createElement('canvas')
      c.width = 640
      c.height = 480
      const ctx = c.getContext('2d')
      ctx.drawImage(document.querySelector('canvas'), 0, 0)
      // Compare star centers with the surrounding panel on the actual canvas.
      const pixel = x => ctx.getImageData(x * 2, 86 * 2, 1, 1).data.join()
      const filled = [114, 159, 204].map(x => pixel(x) !== pixel(65))
      resolve({ png: c.toDataURL().split(',')[1], filled })
    })))
    if (expected) assert.deepEqual(filled, [1, 2, 3].map(i => i <= expected), name)
    const bytes = Buffer.from(png, 'base64')
    assert.ok(bytes.length > 5000, 'blank frame ' + name)
    writeFileSync('build/quay-' + name + '.png', bytes)
  }
  async function click(x, y, button = 'left') {
    const canvas = page.locator('canvas')
    const { width, height } = await canvas.boundingBox()
    await canvas.click({ button, position: { x: x * width / 320, y: y * height / 240 } })
    await page.evaluate(() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve))))
  }
  async function check(n, stars, path, pushes = 0) {
    await page.waitForFunction(([n, stars, path, pushes]) => {
      const slots = JSON.parse(localStorage.getItem('pixel-arcade/1/crate-quay') || '{}')
      const last = Object.values(slots).map(raw => atob(raw).split('#')[0].split(' '))
        .sort((a,b) => b[1] - a[1])[0]
      return last && +last[2] === pushes && +last[4] === n && last[5] === stars && last[6] === path
    }, [n, stars, path, pushes], { timeout: 3000 })
  }
  for (const [i, line] of routes.entries()) {
    const [room, par, path] = line.split(' ')
    const n = i + 1
    assert.equal(+room, n)
    assert.match(path, /^[UDLR]+$/)
    const stars = '3'.repeat(i)
    if (i) await check(n, stars, '')
    await frame(n)
    if (n === 1) {
      await page.keyboard.press('Escape')
      await frame('pause')
      for (const key of ['ArrowDown', 'ArrowDown', 'Enter']) await page.keyboard.press(key)
      await frame('locked')
      await click(160, 120, 'right') // Pick the first room.
      await page.keyboard.press('ArrowLeft')
      await page.keyboard.press('ArrowLeft')
      await check(1, '', 'LL')
      await click(160, 120)
      await check(1, '', 'L') // Exactly one undo, even with both SDL and the host listening.
      await click(160, 120)
      await check(1, '', '')
    }
    for (const [j, key] of [...path].entries()) {
      await page.keyboard.press({ U:'ArrowUp', D:'ArrowDown', L:'ArrowLeft', R:'ArrowRight' }[key])
      if (n === 20 && [2,3,33].includes(j)) await frame('cargo-' + j)
    }
    await check(n, stars + '3', path, +par)
    if (n === 19) {
      await page.reload()
      await ready()
      await page.keyboard.press('z')
      await check(n, stars, path.slice(0,-1), +par - 1)
      await page.keyboard.press({ U:'w', L:'a', D:'s', R:'d' }[path.at(-1)])
      await check(n, stars + '3', path, +par)
    }
    await frame(n === 20 ? 'finish' : 'clear-' + n, 3)
    if (n === 2) {
      // The result shows this run, even when an earlier three survives.
      for (const [pushes, route] of [[6, 'RRDRULUURDLDDRUULUR'], [8, 'RRDRULUURDLDDRULUURDLDDRUULUR']]) {
        if (pushes === 6) {
          await page.keyboard.press('ArrowLeft')
          await frame('retry', 3)
          await page.keyboard.press('Enter')
        } else await click(104, 172)
        await check(n, '33', '')
        for (const key of route) await page.keyboard.press({ U:'w', L:'a', D:'s', R:'d' }[key])
        await check(n, '33', route, pushes)
        await frame('pushes-' + pushes, pushes === 6 ? 2 : 1)
      }
      await page.reload()
      await ready()
      await frame('restored', 1)
    }
    if (n === 1 || n === 20) {
      await click(160, 172) // Gap between cards.
      await check(n, stars + '3', path, +par)
      await page.keyboard.press('ArrowLeft')
      await click(216, 172) // Click overrides the keyboard selection.
    } else await page.keyboard.press('Enter')
    console.log(room.padStart(2, '0'), par, 'pushes at par, gold PASS')
  }
  await page.waitForSelector('#pause[aria-pressed=true]')
  await frame('rooms')
  // A damaged sole slot must not strand the player or get overwritten.
  const key = 'pixel-arcade/1/crate-quay'
  const bad = JSON.stringify({ 'quay0.sav': btoa('damaged') })
  await page.evaluate(([k, v]) => localStorage.setItem(k, v), [key, bad])
  await page.reload()
  await ready()
  for (const code of ['ArrowRight', 'Escape', 'ArrowUp', 'Enter']) await page.keyboard.press(code)
  await frame('leave')
  await page.keyboard.press('Enter') // Cancel is selected.
  await page.waitForSelector('#pause[aria-pressed=true]')
  for (const code of ['ArrowUp', 'Enter', 'ArrowDown', 'Enter']) await page.keyboard.press(code)
  await page.waitForSelector('#crate-quay:focus')
  assert.equal(await page.evaluate(k => localStorage.getItem(k), key), bad)
  console.log('PASS damaged save, cancel and confirmed exit without writes')
  assert.deepEqual(errors, [])
} finally {
  await browser.close()
}
