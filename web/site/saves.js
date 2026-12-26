// Each game commits a checksummed checkpoint with rename(). Mirror only those
// completed slots. Synchronous, small records also survive an immediate reload.
export function mountSaves({ FS, ENV }, game, warn) {
  const root = game.folder ? `/home/web_user/love/${game.id}/${game.folder}` : '/save'
  const key = `pixel-arcade/${game.saveVersion ?? 1}/${game.id}`
  const files = new Map(game.slots.map(name => [root + '/' + name, name]))
  let slots = {}
  let previous
  let locked = false
  FS.mkdirTree(root)
  ENV.POCKET_SAVE_DIR = ENV.BOOM_CAVES_SAVE = root
  try {
    previous = localStorage.getItem(key)
    if (previous !== null) {
      slots = JSON.parse(previous)
      const entries = Object.entries(slots)
      locked = !entries.length
      for (const [file, data] of entries) {
        // A bad slot must not hide a good backup that comes after it.
        try {
          const bytes = game.slots.includes(file) && typeof data === 'string' && atob(data)
          if (bytes) FS.writeFile(root + '/' + file, Uint8Array.from(bytes, c => c.charCodeAt(0)))
          else locked = true
        } catch {
          locked = true
        }
      }
    }
  } catch {
    locked = true
  }
  if (locked) warn('Saving is off. Your previous progress will stay untouched.')

  // Another tab can save and reset between retries of our first checkpoint.
  // Invalidate even a null baseline: getItem never returns undefined.
  addEventListener('storage', event => {
    if (event.key === key && event.newValue === null && event.storageArea === localStorage) previous = undefined
  })

  function stale() {
    if (localStorage.getItem(key) === previous) return false
    locked = true
    warn('Progress changed in another tab. Reload to use that save.')
    return true
  }

  // Return real WASI errors to every caller, including repeated Save + Exit.
  // Commit to persistent storage before promoting the temporary file in MEMFS.
  const EIO = 29, ENOSPC = 51
  const rename = FS.rename
  FS.rename = (from, to) => {
    const name = files.get(to)
    if (!name) return rename(from, to)
    if (locked) throw new FS.ErrnoError(EIO)
    let binary = ''
    for (const byte of FS.readFile(from)) binary += String.fromCharCode(byte)
    const updated = { ...slots, [name]: btoa(binary) }
    const next = JSON.stringify(updated)
    try {
      if (!stale()) localStorage.setItem(key, next)
    } catch (error) {
      warn('Couldn’t save. Make space or allow storage, then try again before leaving.')
      throw new FS.ErrnoError(error.name === 'QuotaExceededError' ? ENOSPC : EIO)
    }
    if (locked) throw new FS.ErrnoError(EIO)
    previous = next
    slots = updated
    warn('')
    return rename(from, to)
  }

  return function resetSave() {
    try {
      if (stale()) return false
      localStorage.removeItem(key)
      locked = true // Block any final checkpoint while the page reloads.
      return true
    } catch {
      warn('Couldn’t reset the save. Allow browser storage and try again.')
      return false
    }
  }
}
