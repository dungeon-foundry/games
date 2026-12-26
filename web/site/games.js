// Face buttons use the browser's standard positions: bottom, right, left, top.
// The keyboard letters in those positions also drive the LÖVE diagrams.
export const games = [
  {
    id: 'duck-and-cover', title: 'Duck & Cover', color: '#ffda58',
    goal: 'Lead the ducklings home',
    tip: 'Lay an egg by a crate, then turn a corner to dodge the blast.',
    folder: 'pond', slots: ['nest0.dat', 'nest1.dat'], keys: 'XZVC',
    move: 'Move', pause: 'Esc',
    actions: [['Z', 1, 'Select / lay egg'], ['X', 0, 'Kick / back'], ['C', 3, 'Shield'], ['V', 2, 'Remote pop']],
  },
  {
    id: 'monster-garden', title: 'Monster Garden', color: '#ff906e',
    goal: 'Pop the veggie monsters',
    tip: 'Shoot the first radish. Jump and shoot to hit the next two together!',
    slots: ['sprout0.sav', 'sprout1.sav'],
    move: 'Run / aim', pause: 'Enter',
    // Monster Garden's PLAY, PAUSE, REST, DOWN, MAP and FINISH modes.
    start: ['Pause', 'Resume', '', 'Retry', 'Back', 'Exit'],
    actions: [['Z', 1, 'Shoot / pick'], ['X', 0, 'Jump / back'], ['↓ X', 0, 'Drop through', 'down']],
  },
  {
    id: 'pocket-digger', title: 'Pocket Digger', color: '#70ddff',
    goal: 'Dig for gems and pals',
    tip: 'Swing once, then dig left and down. Hold the map button for a lift home.',
    slots: ['flight-1.sav', 'flight-2.sav', 'flight-3.sav'],
    move: 'Dig / move', pause: 'Esc',
    actions: [['Space', 0, 'Swing / pick'], ['X', 1, 'Map / back'], ['X', 1, 'Lift home', 'hold']],
  },
  {
    id: 'boom-caves', title: 'Boom Caves', color: '#f5a1df',
    goal: 'Free the little puffs',
    tip: 'Toss once to see where the bomb lands. Change its angle and power to reach more puffs.',
    slots: ['grotto-a.sav', 'grotto-b.sav'],
    move: 'Aim / power', pause: 'Esc',
    actions: [['Space', 0, 'Toss / pick'], ['Z', 1, 'Undo / back'], ['C', 2, 'Change bounce'], ['R', 3, 'Retry']],
  },
  {
    id: 'sprout-spout', title: 'Sprout Spout', color: '#8de789',
    goal: 'Water the sleepy flowers',
    tip: 'Put the first bend in the gap and send water through it. Try to reach the stars, too!',
    folder: 'beds', slots: ['bed0.sav', 'bed1.sav'], keys: 'BAYX',
    move: 'Move', pause: 'Esc',
    actions: [['A', 1, 'Place / pick'], ['X', 3, 'Turn pipe'], ['B', 0, 'Undo / back'], ['Y', 2, 'Send water']],
  },
  {
    id: 'butter-peak', title: 'Butter Peak', color: '#ffba6b',
    goal: 'Climb a mountain of bread',
    tip: 'Hold jump to hop higher. Slide down a wall and jump again to kick away.',
    folder: 'climb', slots: ['pat0.dat', 'pat1.dat'], keys: 'ZCYX',
    move: 'Run', pause: 'Esc',
    actions: [['Z', 0, 'Jump / back'], ['C', 1, 'Pick in menu'], ['X', 3, 'Stats in pause'], ['Y', 2, 'Sound in pause']],
  },
  {
    id: 'tiny-dungeon', title: 'Tiny Dungeon', color: '#c4abff',
    goal: 'Find keys and dodge bosses',
    tip: 'Hold attack to cut the vines, then step through the arch. Dash away from red circles.',
    folder: 'trails', slots: ['trail0.dat', 'trail1.dat'], keys: 'ZX  ',
    move: 'Move', pause: 'Enter',
    actions: [['Z', 0, 'Attack / pick'], ['X', 1, 'Dash / back']],
  },
]
