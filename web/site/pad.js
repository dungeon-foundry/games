// The Gamepad API standardizes positions, not the letters printed on them.
const positions = ['Bottom', 'Right', 'Left', 'Top']
const controls = [0, 1, 2, 3, 8, 9, 12, 13, 14, 15, 16, 17]

function labels(id) {
  if (/nintendo|joy-con|057e/i.test(id)) return 'BAYX'
  if (/xbox|xinput|045e/i.test(id)) return 'ABXY'
  return '    '
}

export function diagram(position, letters) {
  const box = document.createElement('span')
  box.className = 'cluster'
  box.setAttribute('aria-hidden', 'true')
  for (let i = 0; i < 4; i++) {
    const dot = document.createElement('i')
    if (i === position) {
      dot.className = 'lit'
      dot.textContent = letters[i]
    }
    box.append(dot)
  }
  return [box, positions[position]]
}

// Navigation can carry a held button into a fresh page. Also wait for a
// neutral sample on connection and after focus returns or a pad is replaced.
export function watchPad(active, change, connected, shoulder = false) {
  const inputs = shoulder ? [...controls, 4, 5] : controls
  let index, id, letters, ready = false
  const last = []
  function disconnect() {
    if (index === undefined) return
    index = id = letters = undefined
    ready = false
    connected(undefined, true)
  }
  // A controller can reconnect to the very same slot between animation frames.
  addEventListener('gamepaddisconnected', event => {
    if (event.gamepad.index === index) disconnect()
  })
  function poll() {
    requestAnimationFrame(poll)
    const pad = Array.from(navigator.getGamepads()).find(p => p?.mapping === 'standard' && p.connected !== false)
    if (index !== pad?.index || id !== pad?.id) {
      disconnect()
      index = pad?.index
      id = pad?.id
    }
    if (!pad || !active()) {
      ready = false
      return
    }
    let neutral = true
    for (const key of inputs) {
      let value = key < 16 ? Number(!!pad.buttons[key]?.pressed) : pad.axes[key - 16]
      if (Math.abs(value) <= .3) value = 0
      if (value) neutral = false
      if (ready && value !== last[key]) change(key, value, letters)
      last[key] = value
    }
    if (neutral) {
      ready = true
      if (!letters) {
        letters = labels(id)
        connected(letters, false)
      }
    }
  }
  if (navigator.getGamepads) requestAnimationFrame(poll)
  return () => { ready = false }
}

// One captured thumb slides around the D-pad. Each face button can be held
// independently, even when another finger moves or is cancelled.
export function touchPad(root, begin, change, wheelOpen) {
  // Pointer events drive these controls. Cancel any compatibility click too.
  for (const type of ['touchstart', 'click']) {
    root.addEventListener(type, event => event.preventDefault(), { passive: false })
  }
  const dpad = root.querySelector('#dpad')
  const [up, left, right, down] = dpad.children
  const fingers = new Map()
  let endingTap = false
  function press(button, down) {
    if (button.classList.contains('held') === down) return
    button.classList.toggle('held', down)
    change(Number(button.dataset.pad), Number(down))
  }
  function slide(event) {
    if (fingers.get(dpad)?.pointerId !== event.pointerId) return
    const box = dpad.getBoundingClientRect()
    const x = (event.clientX - box.left) / box.width
    const y = (event.clientY - box.top) / box.height
    // The middle cell is neutral. Corners press both adjacent directions.
    press(up, y < 1 / 3)
    press(left, x < 1 / 3)
    press(right, x > 2 / 3)
    press(down, y > 2 / 3)
  }
  dpad.addEventListener('pointermove', slide)
  // Drag from Siltwake's X with one pointer, or use a second thumb on the pad.
  const wheel = root.closest('.siltwake') && root.querySelector('#face [data-pad="3"]')
  // A swipe before the wheel opens must never become a walking input.
  let pending
  function steer() {
    if (!pending || !wheelOpen()) return
    const event = pending
    pending = undefined
    const origin = fingers.get(wheel)
    if (fingers.has(dpad)) return
    const x = event.clientX - origin.clientX, y = event.clientY - origin.clientY
    const threshold = Math.max(12, Math.hypot(x, y) * .38)
    press(up, y < -threshold)
    press(down, y > threshold)
    press(left, x < -threshold)
    press(right, x > threshold)
  }
  wheel?.addEventListener('pointermove', event => {
    if (fingers.get(wheel)?.pointerId !== event.pointerId) return
    pending = event
    steer()
  })
  for (const area of [dpad, ...root.querySelectorAll('#face button')]) {
    area.addEventListener('pointerdown', event => {
      event.preventDefault()
      if (fingers.has(area) || !begin()) return
      fingers.set(area, event)
      area.setPointerCapture(event.pointerId)
      if (area === dpad) slide(event)
      else press(area, true)
    })
    function release(event) {
      if (fingers.get(area)?.pointerId !== event.pointerId) return
      fingers.delete(area)
      // The tap's default focus change can follow pointerup.
      if (event.pointerType === 'touch' && event.type === 'pointerup') {
        endingTap = true
        requestAnimationFrame(() => { endingTap = false })
      }
      if (area === wheel) pending = undefined
      if (area !== dpad) press(area, false)
      if (area === dpad || (area === wheel && !fingers.has(dpad))) {
        for (const button of dpad.children) press(button, false)
      }
    }
    for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) area.addEventListener(type, release)
  }
  return {
    steer,
    get touching() { return endingTap || [...fingers.values()].some(event => event.pointerType === 'touch') },
    reset() {
      endingTap = false
      pending = undefined
      fingers.clear()
      for (const button of root.querySelectorAll('.held')) button.classList.remove('held')
    },
  }
}
