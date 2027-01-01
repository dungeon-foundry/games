import { games } from './games.js'
import { diagram, touchPad, watchPad } from './pad.js'
import { start } from './runtime.js'

const byId = id => document.getElementById(id)
const topPicks = ['sunken-summit', 'duck-and-cover', 'bellforge', 'quiver-deep', 'siltwake']
const focused = () => !document.hidden && document.hasFocus()
const url = new URL(location.href)
if (url.searchParams.get('play') === 'butter-peak') {
  url.searchParams.set('play', 'sunken-summit')
  history.replaceState(history.state, '', url)
}
const selected = url.searchParams.get('play')
const game = games.find(item => item.id === selected)
if (game) player(game)
else gallery()

function onBlur(blur) {
  addEventListener('blur', blur)
  document.addEventListener('visibilitychange', () => { if (document.hidden) blur() })
  addEventListener('pagehide', blur)
}

function gallery() {
  byId('gallery').hidden = false
  const list = byId('games')
  const template = byId('card').content.firstElementChild
  function addCard(game, pick) {
    const card = template.cloneNode(true)
    card.id = game.id
    card.href = '?play=' + game.id
    // Browser Back can reload the gallery without restoring its focused link.
    card.addEventListener('click', event => {
      if (!event.metaKey && !event.ctrlKey && !event.shiftKey && !event.altKey) {
        history.replaceState(history.state, '', '#' + card.id)
      }
    })
    card.style.setProperty('--accent', game.color)
    card.querySelector('img').src = game.id + '.png'
    card.querySelector('strong').textContent = game.title
    card.querySelector('.goal').textContent = game.goal
    byId(pick ? 'top-picks' : 'all-games').append(card)
  }
  for (const id of topPicks) addCard(games.find(game => game.id === id), true)
  for (const game of games) if (!topPicks.includes(game.id)) addCard(game, false)
  const cards = [...list.querySelectorAll('.game')]
  let current = cards.find(c => '#' + c.id === location.hash.replace(/^#pick-/, '#')) || cards[0]
  list.addEventListener('focusin', event => { current = event.target })
  list.addEventListener('focusout', () => current.classList.remove('selected'))
  function focus(card) {
    card.focus({ preventScroll: true })
    card.classList.add('selected')
    card.scrollIntoView({ block: 'nearest' })
  }
  if (location.hash) focus(current)
  else if (!matchMedia('(pointer: coarse)').matches) current.focus({ preventScroll: true })

  function move(direction) {
    const horizontal = direction === 'Left' || direction === 'Right'
    const step = direction === 'Left' || direction === 'Up' ? -1 : 1
    const index = cards.indexOf(current)
    let target = cards[index + step]
    if (!horizontal) {
      // Read the actual wrapped rows, including the centered last row.
      const dy = c => (c.offsetTop - current.offsetTop) * step
      const dx = c => Math.abs(c.offsetLeft - current.offsetLeft)
      target = cards.filter(c => dy(c) > 0).sort((a, b) => dy(a) - dy(b) || dx(a) - dx(b))[0]
    }
    focus(target || current)
  }
  addEventListener('keydown', event => {
    if (event.altKey || event.ctrlKey || event.metaKey) return
    if (event.key === 'Enter' && event.repeat) event.preventDefault()
    if (event.code === 'Space' && (event.target === current || event.target === document.body)) {
      event.preventDefault()
      if (!event.repeat) current.click()
    } else if (event.key.startsWith('Arrow')) {
      event.preventDefault()
      move(event.key.slice(5))
    } else if (event.key === 'Enter' && document.activeElement === document.body && !event.repeat) {
      current.click()
    }
  })
  const axes = [0, 0]
  const resetPad = watchPad(focused, (key, value) => {
    if (key >= 16) {
      const axis = key - 16
      const sign = Math.abs(value) >= .55 ? Math.sign(value) : 0
      if (sign && sign !== axes[axis]) move(axis ? (sign > 0 ? 'Down' : 'Up') : (sign > 0 ? 'Right' : 'Left'))
      if (!value || sign) axes[axis] = sign
    } else if (value && key >= 12) move(['Up', 'Down', 'Left', 'Right'][key - 12])
    else if (value && (key === 0 || key === 9)) current.click()
  }, letters => {
    axes.fill(0)
    byId('controller').classList.toggle('connected', !!letters)
    byId('controller').querySelector('span').textContent = letters ? 'Connected' : 'Gamepad'
    if (letters) {
      focus(current)
      byId('choose').textContent = 'D-pad / left stick'
      byId('play').replaceChildren(...diagram(0, letters), ' to play')
    } else {
      byId('choose').textContent = 'Arrow keys to choose'
      byId('play').textContent = 'Enter or Space to play'
    }
  })
  onBlur(() => {
    resetPad()
    axes.fill(0)
  })
}

function faceButton(position, swapped) {
  return swapped && position < 2 ? 1 - position : position
}

function controls(game, letters, swapped, touch, space, state) {
  const list = byId('controls')
  const padTitle = game.id === 'siltwake' ? 'On-screen controls' : 'Touch controls'
  byId('controls-title').textContent = touch ? padTitle : letters ? 'Controller' : 'Keyboard + mouse'
  list.replaceChildren()
  function row(action, ...buttons) {
    const term = document.createElement('dt')
    const description = document.createElement('dd')
    term.append(...buttons)
    description.textContent = action
    list.append(term, description)
  }
  function key(label) {
    const kbd = document.createElement('kbd')
    kbd.textContent = label
    return kbd
  }
  function mouseIcon(right) {
    const icon = document.createElement('span')
    icon.className = right ? 'mouse right' : 'mouse'
    icon.role = 'img'
    icon.title = icon.ariaLabel = right ? 'Right click' : 'Left click'
    return icon
  }
  const building = game.id === 'siltwake' && state === 6
  if (!letters && game.id === 'siltwake') {
    if (building) {
      row('Target a square', 'Point')
      row('Travel', key('WASD'), key('←↑↓→'))
      row('Choose piece', 'Scroll or click')
      row('Previous / next', key('Q'), key('E'), 'or L/R')
      row('Place', mouseIcon(false), key('Space'), key('C'))
      row('Remove', mouseIcon(true), key('Z'))
      row('Play', key('B'), key('G'))
    } else if (state === 0) {
      row('Move', key('WASD'))
      row('Aim', 'Point')
      row('Move / aim', key('←↑↓→'))
      row('Mine / use', mouseIcon(false), key('Space'), key('C'))
      row('Spray', mouseIcon(true), key('V'), key('Y'))
      row('Boost', key('Shift'), key('Z'))
      row('Dig and fly up', key('F'))
      row('Tap to cycle. Hold and point, then release.', key('X'))
      row('Aim in place', key('R'))
      row('Build', key('B'), key('G'))
    } else {
      row('Choose', key('WASD'), key('←↑↓→'))
      row('Confirm', mouseIcon(false), key('Space'), key('C'))
      row('Back', mouseIcon(true), key('Z'))
    }
    row(byId('pause').textContent, key(game.pause))
    return
  }
  const move = building ? 'Move cursor' : game.move
  if (letters) row(move, touch ? 'D-pad' : 'D-pad / left stick')
  else row(move, key('←↑↓→'), key('WASD'))
  const actions = building ? game.build : game.actions
  for (const [label, position, action, extra] of actions) {
    const face = faceButton(position, swapped)
    if (letters && game.id === 'siltwake' && face >= 4) {
      const side = face === 4 ? 'L' : 'R'
      row(action, key(face === 8 ? 'Select' : side + (letters[0] === 'A' ? 'B' : '1')))
      continue
    }
    const buttons = letters ? diagram(face, letters) : [key(label)]
    if (!letters) {
      const mouse = game.actions.slice(0, 2).findIndex(a => a[1] === position)
      if (mouse >= 0) buttons.unshift(mouseIcon(mouse))
      if (space === position && label !== 'Space' && !extra) buttons.push(key('Space'))
      if (game.aliases?.KeyV === position) buttons.push(key('V'))
      if (game.aliases?.ShiftLeft === position) buttons.push(key('Shift'))
    }
    if (extra === 'down') buttons.unshift(letters ? '↓' : key('↓'))
    if (extra === 'hold') buttons.unshift('Hold')
    row(action, ...buttons)
  }
  const pause = byId('pause')
  if (!touch && !pause.disabled) row(pause.textContent, key(letters ? 'Start / +' : game.pause))
}

function player(game) {
  const startLabels = game.start || { '-1': 'Select', 0: 'Pause', 1: 'Resume' }
  const canvas = byId('canvas')
  const cover = byId('cover')
  const undo = byId('undo')
  const pause = byId('pause')
  const sound = byId('sound')
  const reset = byId('reset')
  const back = byId('back')
  byId('player').hidden = false
  byId('player').style.setProperty('--accent', game.color)
  byId('game-title').textContent = game.title
  byId('tip').hidden = !game.tip
  byId('tip').textContent = game.tip || ''
  const title = game.title + ' · ' + document.title
  document.title = title
  canvas.setAttribute('aria-label', game.title)
  back.href = './#' + game.id

  let runtime, audio, state, swapped, letters, stopped = false
  let gardenQuietSince = null
  let touch = matchMedia('(any-pointer: coarse)').matches
  const shoulder = game.id === 'siltwake'
  if (shoulder) {
    byId('player').classList.add('siltwake')
    for (const index of [5, 4, 8]) {
      const extra = document.createElement('button')
      extra.dataset.pad = index
      byId('face').append(extra)
    }
  }
  const touchLetters = shoulder || game.engine === 'godot' ? 'BAYX' : 'ABXY'
  for (const button of byId('face').children) {
    const index = Number(button.dataset.pad)
    button.textContent = ({ 4: 'L1', 5: 'R1', 8: 'Select' })[index] ?? touchLetters[index]
    if (!game.slots || game.id === 'bellforge' || game.id === 'duck-and-cover') {
      button.hidden = !game.actions.some(([, position]) => position === index)
    }
  }
  if (touch) letters = touchLetters
  function prompts(layout, tapping = false) {
    if (shoulder && layout && runtime) runtime._webPoint(-1, 0, 0)
    if (letters === layout && tapping === touch) return
    letters = layout
    touch = tapping
    if (runtime) runtime.letters = letters
    controls(game, letters, swapped, touch, bindings.Space, state)
  }
  function warn(message) {
    byId('warning').textContent = message
    byId('warning').hidden = !message
  }
  function fail() {
    stopped = true
    pause.disabled = true
    cover.hidden = false
    cover.textContent = 'The game couldn’t start. Reload the page to try again.'
  }
  let editPending = false
  function frame(mode, swap, quit) {
    editPending = false
    if (stopped) return
    if (quit) {
      // The game can keep reporting quit until the gallery loads.
      stopped = true
      location.replace(back.href)
      return
    }
    if (state === undefined) {
      // SDL replaces the tab title when it creates the game window.
      document.title = title
      canvas.classList.add('ready')
      cover.hidden = true
      if (!focused() || document.activeElement !== canvas) queueMicrotask(blur)
      audio = runtime?.audioContext?.() || runtime?.SDL3?.audioContext
      if (audio) {
        const update = () => { sound.hidden = audio.state === 'running' }
        audio.addEventListener('statechange', update)
        update()
      }
    }
    pad.steer()
    if (mode !== state || swap !== swapped) {
      if (game.id === 'monster-garden') {
        // Jump taps can continue onto the seed cards, ending and its map.
        // Mode 2 from Pause is a save prompt, not a seed choice.
        const cards = mode === 2 && (state === 0 || state === undefined)
        const guard = cards || mode === 5 || (state === 5 && mode === 4)
        gardenQuietSince = guard ? performance.now() : null
        byId('tip').textContent = guard
          ? 'Move to choose or release Space for half a second, then press Space. Z picks immediately.'
          : game.tip
      }
      if (shoulder && state !== undefined) {
        releaseMouse()
        button('ShiftLeft', 0, false)
        button('ShiftRight', 0, false)
        for (const [source, action] of held) if (action === 18) button(source, action, false)
      }
      state = mode
      // Only change future presses. A held key releases its original button.
      if (game.menuSpace !== undefined) bindings.Space = state === 0 ? game.aliases.Space : game.menuSpace
      const label = startLabels[state]
      undo.textContent = state === 1 ? 'Back' : 'Undo'
      pause.disabled = !label
      pause.textContent = label || 'Start'
      pause.setAttribute('aria-pressed', state === 1)
      pause.classList.toggle('play-icon', label === 'Resume')
      pause.classList.toggle('no-icon', state < 0 || state > 1)
      swapped = swap
      controls(game, letters, swapped, touch, bindings.Space, state)
    }
  }
  const focus = () => canvas.focus({ preventScroll: true })
  const ready = () => runtime && state !== undefined && !stopped
  const active = () => ready() && focused() && document.activeElement === canvas
  // The host sees one virtual pad. Release a button only after its last
  // source lets go, even if the player changed the swap setting meanwhile.
  const held = new Map()
  function button(source, index, down) {
    if (held.has(source) === !!down) return
    // Keep later wheel and shoulder presses from changing a captured edit.
    if (editPending && down && (index === 4 || index === 5)) return
    // A fresh menu move distinguishes a pick from continuing jump taps.
    if (down && gardenQuietSince !== null && ((state === 2 && index >= 14) || (state === 4 && index >= 12))) {
      gardenQuietSince = null
      byId('tip').textContent = game.tip
    }
    if (!down) {
      index = held.get(source)
      held.delete(source)
    }
    if (![...held.values()].includes(index)) {
      if (shoulder && index === 18) runtime._webClimb(Number(down))
      else runtime._webInput(index, Number(down))
    }
    if (down) held.set(source, index)
  }
  const resetPad = watchPad(active, (key, value, layout) => {
    if (value) {
      unlock()
      prompts(layout)
    }
    if (key >= 16) runtime._webInput(key, value)
    else button(key, key, value)
  }, (layout, removed) => {
    if (removed && ready()) {
      blur()
      runtime._webInput(-2, 0)
    }
    if (!touch) prompts(layout)
  }, shoulder)

  function blur() {
    held.clear()
    mouse = undefined
    resetPad()
    if (ready()) {
      runtime._webInput(-1, 0)
      // The neutral sample after a blur is consumed by the browser gate.
      runtime._webInput(16, 0)
      runtime._webInput(17, 0)
    }
    pad.reset()
    // Navigation can close the context while suspend is pending.
    if (!focused() && audio?.state === 'running') {
      audio.suspend().catch(() => {})
    }
  }
  canvas.addEventListener('blur', event => {
    // A pad tap can blur the canvas even with pointerdown canceled.
    if (pad.touching && focused() && (!event.relatedTarget || byId('touch').contains(event.relatedTarget))) {
      queueMicrotask(() => { if (pad.touching && focused()) focus() })
    } else blur()
  })
  onBlur(blur)

  function unlock() {
    if (audio && audio.state !== 'running') audio.resume().catch(() => { sound.hidden = false })
  }
  addEventListener('pointerdown', unlock, true)
  // A missed tap can synthesize a mousedown that blurs the canvas and pauses play.
  byId('player').addEventListener('pointerdown', event => {
    if (event.pointerType === 'touch' && document.activeElement === canvas &&
        !event.target.closest('a, button, canvas')) event.preventDefault()
  })
  const bindings = {
    ArrowUp: 12, KeyW: 12, ArrowDown: 13, KeyS: 13,
    ArrowLeft: 14, KeyA: 14, ArrowRight: 15, KeyD: 15,
    ...game.aliases,
  }
  const clicks = game.actions.slice(0, 2)
  for (const [label, position] of game.actions) {
    bindings[label === 'Space' ? label : 'Key' + label] = position
  }
  addEventListener('keydown', event => {
    if (shoulder && (event.isComposing || event.target !== canvas || event.target.isContentEditable)) return
    if (event.code === 'Space' && event.target === canvas) event.preventDefault()
    if (event.key === 'Tab' || event.ctrlKey || event.metaKey || event.altKey || !active()) {
      event.stopImmediatePropagation()
      return
    }
    if (event.repeat) {
      event.stopImmediatePropagation()
      event.preventDefault()
      return
    }
    unlock()
    prompts(undefined)
    // Follow the printed letter across layouts, but release by physical key.
    const letter = /^[a-z]$/i.test(event.key) ? 'Key' + event.key.toUpperCase() : undefined
    const extras = state === 0 ? game.playKeys : state === 6 ? game.buildKeys : undefined
    const position = bindings[letter] ?? game.shortcuts?.[letter] ?? extras?.[letter] ??
      bindings[event.code] ?? extras?.[event.code]
    if (position !== undefined) {
      event.preventDefault()
      event.stopImmediatePropagation()
      if (event.code === 'Space' && gardenQuietSince !== null && performance.now() - gardenQuietSince < 500) return
      if (shoulder && (event.code.startsWith('Arrow') || position === 3 || position === 5 ||
          (runtime.wheel && position >= 12))) runtime._webPoint(-1, 0, 0)
      button(event.code || event.key, faceButton(position, swapped), true)
    } else if (game.shortcuts?.[event.code] !== undefined) {
      // SDL also binds these physical keys. Only the printed shortcuts should fire.
      event.stopImmediatePropagation()
    }
  }, true)
  addEventListener('keyup', event => {
    const source = event.code || event.key
    if (source === 'Space' && event.target === canvas && gardenQuietSince !== null) {
      // Restart the quiet period even for a rejected tap.
      gardenQuietSince = performance.now()
    } else if (!held.has(source)) return
    event.stopImmediatePropagation()
    button(source, undefined, false)
  }, true)

  // Only the first and last mouse button generate pointerdown/up.
  // Chord changes arrive as pointermove with a new buttons mask.
  let mouse
  function releaseMouse() {
    mouse = undefined
    button('mouse0', 0, false)
    button('mouse1', 0, false)
  }
  function point(event, click = 0) {
    const rect = canvas.getBoundingClientRect()
    const x = Math.floor((event.clientX - rect.left) * 320 / rect.width)
    const y = Math.floor((event.clientY - rect.top) * 240 / rect.height)
    return runtime._webPoint(x, y, click)
  }
  if (shoulder) {
    byId('player').addEventListener('contextmenu', event => {
      if (event.target.closest('#screen, #touch')) event.preventDefault()
    })
    canvas.addEventListener('pointermove', event => {
      if (!active() || event.pointerType !== 'mouse' || (event.buttons && mouse !== event.pointerId)) return
      prompts(undefined)
      point(event)
    })
    canvas.addEventListener('pointerleave', event => {
      if (ready() && event.pointerType === 'mouse') runtime._webPoint(-1, 0, 0)
    })
    canvas.addEventListener('wheel', event => {
      if (state !== 6 || !active() || !event.deltaY || event.ctrlKey || event.metaKey || event.altKey) return
      event.preventDefault()
      prompts(undefined)
      button('scroll', event.deltaY > 0 ? 5 : 4, true)
      button('scroll', 0, false)
    }, { passive: false })
  }
  function mouseButtons(event) {
    if (event.pointerId !== mouse) return
    if (shoulder && (event.type === 'lostpointercapture' || event.type === 'pointercancel')) {
      releaseMouse()
      runtime._webPoint(-1, 0, 0)
      return
    }
    const mask = event.type === 'pointercancel' ? 0 : event.buttons
    for (const [i, [, position]] of clicks.entries()) {
      const action = shoulder && state === 0 && i === 1 ? 2 : position
      button('mouse' + i, faceButton(action, swapped), !!(mask & (1 << i)))
    }
    if (!mask) mouse = undefined
  }
  canvas.addEventListener('contextmenu', event => event.preventDefault())
  canvas.addEventListener('pointerdown', event => {
    if (event.pointerType !== 'mouse' || !(event.buttons & 3) || !ready()) return
    focus()
    prompts(undefined)
    // Crate Quay uses LÖVE's mouse coordinates to hit-test its result cards.
    if (game.id === 'crate-quay') return
    event.preventDefault()
    if (shoulder) {
      if (event.ctrlKey || event.altKey || event.metaKey || !point(event, event.buttons & 3)) return
      if (state === 6) {
        // Exactly one edit per press, even if dragged across other squares.
        const action = event.button === 0 ? 1 : 0
        editPending = true
        button('edit', action, true)
        button('edit', action, false)
        return
      }
    }
    mouse = event.pointerId
    canvas.setPointerCapture(mouse)
    mouseButtons(event)
  })
  // Chromium can lose capture while the second button is still down.
  for (const type of ['pointermove', 'pointerup', 'pointercancel', 'lostpointercapture']) addEventListener(type, mouseButtons)
  sound.addEventListener('click', () => { unlock(); focus() })
  undo.hidden = game.id !== 'crate-quay'
  undo.addEventListener('click', () => {
    if (!ready()) return
    focus()
    button('undo', 0, true)
    button('undo', 0, false)
  })
  for (const button of [pause, sound, reset, undo]) button.addEventListener('pointerdown', e => e.preventDefault())
  reset.hidden = !game.slots
  reset.addEventListener('click', () => {
    if (!ready()) return
    if (held.size) blur() // The native dialog can swallow key releases.
    if (!confirm(`Reset ${game.title}? You’ll lose all progress and saved settings for this game in this browser.`)) return
    if (!runtime.resetSave()) return
    stopped = true
    scrollTo(0, 0)
    location.reload()
  })
  if (shoulder) pause.addEventListener('pointerdown', event => {
    if (event.pointerType === 'touch') prompts(touchLetters, true)
  })
  pause.addEventListener('click', () => {
    focus()
    unlock()
    runtime._webInput(9, 1)
    runtime._webInput(9, 0)
  })
  const pad = touchPad(byId('touch'), () => {
    if (!ready()) return false
    focus()
    prompts(touchLetters, true)
    return true
  }, (key, value) => button('touch' + key, key, value), () => runtime?.wheel)
  focus()
  start(game, canvas, letters, frame, warn, fail).then(module => {
    runtime = module
    runtime.letters = letters
    reset.disabled = false
  }).catch(fail)
}
