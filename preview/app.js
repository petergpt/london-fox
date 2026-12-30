// Inputs are embedded at build time. Nothing on this page needs a server.
const $ = id => document.getElementById(id)
const screen = $('screen')
const views = $('views')
const player = $('player')
const poses = $('poses')
const moments = $('moments')
const play = $('play')
const scrub = $('scrub')
const quality = $('quality')
const status = $('status')
const config = new URLSearchParams(location.hash.slice(1))
const reduced = matchMedia('(prefers-reduced-motion: reduce)')
const head = model.type === 'head'
const motion = model.animated
const lastFrame = model.count - 1
const duration = 49.626
const initialFrame = Number(config.get('frame'))
const pinned = config.has('frame') && Number.isFinite(initialFrame)
const initialView = !head && ['face', 'eyes'].includes(config.get('view')) ? config.get('view') : 'body'
let view = home(initialView)
let playing = motion && !pinned && !reduced.matches
let frame = pinned ? clamp(Math.round(initialFrame), 0, lastFrame) : motion && reduced.matches ? 750 : 0
let time = motion ? frameTime(frame) : 0
let actor, failed = false
let pending = 0, rendering = false, revision = 0, last = 0, settle = 0
let movingUntil = 0
let inset = {top: .1, bottom: .2, side: .05}

function binary(key) {
  const data = key === 'model' ? $('packet').textContent : volumes[key]
  if (key === 'model') $('packet').remove()
  else delete volumes[key]
  if (Uint8Array.fromBase64) return Uint8Array.fromBase64(data)
  // Decoding in multiples of four keeps the temporary strings small.
  const padding = data.endsWith('==') ? 2 : data.endsWith('=') ? 1 : 0
  const bytes = new Uint8Array(data.length * 3 / 4 - padding)
  const chunk = 1 << 20
  for (let i = 0; i < data.length; i += chunk) {
    const part = atob(data.slice(i, i + chunk))
    for (let j = 0; j < part.length; j++) bytes[i * 3 / 4 + j] = part.charCodeAt(j)
  }
  return bytes
}

async function unpack() {
  const stream = new Blob([binary('model')]).stream().pipeThrough(new DecompressionStream('gzip'))
  const raw = await new Response(stream).arrayBuffer()
  const bytes = new Uint8Array(await crypto.subtle.digest('SHA-256', raw))
  if (Array.from(bytes, b => b.toString(16).padStart(2, '0')).join('') !== model.digest) {
    throw Error('Incomplete model. Rebuild this page with fox.py view ' + model.number + '.')
  }
  return raw
}

function error(reason) {
  failed = true
  playing = false
  status.hidden = false
  status.textContent = reason.message || String(reason)
  status.classList.add('failed')
  play.disabled = scrub.disabled = true
  console.error(reason)
}

// Frame zero has a 66 ms exposure. The remaining keys are 40 ms apart.
function frameTime(f) {return f ? .026 + f / 25 : 0}
function sample(t) {return t <= .066 ? t / .066 : Math.min(lastFrame, (t - .026) * 25)}

function updateTime() {
  if (!motion) return
  const label = '0:' + String(Math.floor(time)).padStart(2, '0')
  if ($('elapsed').textContent !== label) $('elapsed').textContent = label
  scrub.value = time
  scrub.style.setProperty('--pct', time / duration * 100 + '%')
  scrub.setAttribute('aria-valuetext', label + ', frame ' + Math.round(frame))
}

function state() {
  play.setAttribute('aria-label', playing ? 'Pause' : 'Play')
  play.querySelector('path').setAttribute('d', playing ? 'M7 5h3v14H7zm7 0h3v14h-3z' : 'M7 5v14l12-7z')
  for (const b of views.children) b.setAttribute('aria-pressed', b.dataset.view === view.focus)
  for (const b of poses.children) b.setAttribute('aria-pressed', Number(b.dataset.frame) === frame)
  for (const b of moments.children) b.setAttribute('aria-pressed', !playing && Number(b.dataset.frame) === frame)
  updateTime()
}

function choose(focus = 'body') {
  view = home(head ? 'body' : focus)
  state()
  refresh()
}

function seek(t, quick = false) {
  playing = false
  last = 0
  if (motion) {
    time = clamp(t, 0, duration)
    frame = sample(time)
    if (Math.abs(Math.round(frame) - frame) < .00001) frame = Math.round(frame)
  } else frame = clamp(Math.round(t), 0, lastFrame)
  state()
  refresh(quick)
}

function jump(n, quick = false) {
  const f = clamp(n, 0, lastFrame)
  seek(motion ? frameTime(f) : f, quick)
}

function toggle() {
  if (!motion || failed) return
  if (!playing && time >= duration) seek(0)
  playing = !playing
  last = 0
  state()
  refresh()
}

function measure() {
  const height = Math.max(1, screen.clientHeight)
  const top = document.querySelector('header').getBoundingClientRect().bottom
  const bottom = document.querySelector('footer').getBoundingClientRect().top
  const short = height < 520 && innerWidth > height
  const compact = innerWidth < 760 && !short
  inset = {
    top: clamp((top + 12) / height, .03, .27),
    bottom: clamp((height - bottom + 8) / height, .04, compact ? .4 : .24),
    side: compact ? .04 : .06
  }
  refresh()
}

function settings(moving) {
  const light = quality.value === 'light'
  const max = quality.value === 'max'
  const high = quality.value === 'high'
  const w = Math.max(1, screen.clientWidth)
  const h = Math.max(1, screen.clientHeight)
  const longest = Math.max(w, h)
  const dpr = Math.max(1, devicePixelRatio)
  const pixels = light ? 1000000 : moving ? 2400000 : 5500000
  let ratio = Math.min(moving ? Math.min(1.6, dpr) : Math.max(1.6, dpr), Math.sqrt(pixels / (w * h)))
  if (max || high) ratio = (max ? 3840 : 2560) / longest
  ratio = Math.min(ratio, actor.device.limits.maxTextureDimension2D / longest)
  return {
    w: Math.max(1, Math.round(w * ratio)), h: Math.max(1, Math.round(h * ratio)),
    passes: moving ? 1 : max ? 25 : light ? 3 : 9,
    fast: moving && !high && !max && (light || view.focus === 'body'),
    budget: light ? 150000 : 430000
  }
}

// One command stream. A gesture supersedes the old accumulation between passes.
function schedule() {
  if (!actor || failed || pending || rendering || document.hidden) return
  pending = requestAnimationFrame(draw)
}

function refresh(quick = false) {
  if (quick) movingUntil = performance.now() + 105
  revision++
  schedule()
}

async function draw(now) {
  pending = 0
  if (failed || document.hidden) return
  rendering = true
  const job = revision
  try {
    if (playing) {
      const dt = last ? Math.max(0, (now - last) / 1000) : 0
      time = (time + dt * Number($('speed').value)) % duration
      frame = sample(time)
      updateTime()
    }
    last = playing ? now : 0
    const moving = playing || performance.now() < movingUntil
    const {w, h, passes, fast, budget} = settings(moving)
    actor.targets(w, h)
    actor.resetHistory()
    actor.quickBudget = budget
    const shot = framing(actor, frame, view, inset)
    shot.taps = passes
    for (let pass = 0; pass < passes && job === revision; pass++) {
      actor.encode(shot, fast, pass)
      if (pass % 2 === 0 || pass + 1 === passes) {
        await actor.device.queue.onSubmittedWorkDone()
        if (failed) return
        status.hidden = true
        screen.dataset.frame = shot.frame.toFixed(3)
        screen.dataset.samples = pass + 1
      }
    }
    if (moving && !playing) {
      clearTimeout(settle)
      settle = setTimeout(() => refresh(), 120)
    }
  } catch (reason) {
    error(reason)
  } finally {
    rendering = false
    if (job !== revision || playing) schedule()
  }
}

const fingers = new Map()
const distance = () => {
  const [a, b] = fingers.values()
  return Math.max(1, Math.hypot(a.x - b.x, a.y - b.y))
}
function zoom(factor) {
  view.zoom = clamp(view.zoom * factor, .35, 8)
  refresh(true)
}

screen.onwheel = e => {
  e.preventDefault()
  zoom(Math.exp(clamp(-e.deltaY * (e.deltaMode ? .055 : e.ctrlKey ? .013 : .0017), -.4, .4)))
}
screen.onpointerdown = e => {
  if (e.button === 2) return
  fingers.set(e.pointerId, {x: e.clientX, y: e.clientY})
  screen.setPointerCapture(e.pointerId)
}
screen.onpointerup = screen.onpointercancel = screen.onlostpointercapture = e => {
  fingers.delete(e.pointerId)
}
screen.onpointermove = e => {
  const point = fingers.get(e.pointerId)
  if (!point) return
  const span = fingers.size === 2 ? distance() : 0
  const dx = e.clientX - point.x, dy = e.clientY - point.y
  point.x = e.clientX
  point.y = e.clientY
  if (span || e.shiftKey || e.buttons === 4) {
    if (span) zoom(distance() / span)
    view.dx = clamp(view.dx + dx / innerWidth / fingers.size, -1, 1)
    view.dy = clamp(view.dy - dy / innerHeight / fingers.size, -1, 1)
  } else {
    const scale = 4.5 / Math.max(310, Math.min(innerWidth, innerHeight)) / Math.sqrt(view.zoom)
    const turn = view.focus === 'body' ? 'yaw' : 'orbitX'
    const tilt = view.focus === 'body' ? 'pitch' : 'orbitY'
    view[turn] += dx * scale
    view[tilt] = clamp(view[tilt] + dy * scale, -1.5, 1.5)
  }
  refresh(true)
}
screen.ondblclick = () => choose()

async function fullscreen() {
  try {
    if (document.fullscreenElement) await document.exitFullscreen()
    else await document.documentElement.requestFullscreen()
  } catch {
    $('full').hidden = true
  }
}
$('full').hidden = !document.fullscreenEnabled
$('full').onclick = fullscreen
document.addEventListener('fullscreenchange', () => {
  const label = document.fullscreenElement ? 'Exit full screen' : 'Full screen'
  $('full').setAttribute('aria-label', label)
  $('full').title = label + ' (F)'
})
$('name').textContent = model.name
$('version').textContent = 'Version ' + String(model.number).padStart(2, '0')
$('reset').onclick = () => choose()
player.hidden = moments.hidden = !motion
poses.hidden = motion
views.hidden = head
if (!motion) {
  const names = head ? ['Front', 'Turn', 'Profile', 'Yawn'] : ['Front', 'Turn', 'Reverse']
  names.forEach((name, i) => {
    const button = document.createElement('button')
    button.dataset.frame = i
    button.textContent = name
    poses.append(button)
  })
}
for (const b of views.children) b.onclick = () => choose(b.dataset.view)
for (const b of document.querySelectorAll('button[data-frame]')) b.onclick = () => jump(Number(b.dataset.frame))
play.onclick = toggle
scrub.oninput = () => seek(Number(scrub.value), true)
quality.onchange = () => {
  $('qualityLabel').textContent = quality.selectedOptions[0].textContent.split(' ')[0]
  refresh()
}
$('speed').onchange = () => {
  $('speedLabel').textContent = $('speed').selectedOptions[0].textContent
}
document.addEventListener('keydown', e => {
  if (e.altKey || e.ctrlKey || e.metaKey || e.target.matches('select')) return
  if (e.key === ' ' && e.target.matches('button:focus-visible')) return
  const actions = {
    ' ': toggle, f: fullscreen, r: () => choose(), '1': () => choose(),
    '2': () => choose('face'), '3': () => choose('eyes'),
    '+': () => zoom(1.2), '=': () => zoom(1.2), '-': () => zoom(1/1.2),
    arrowleft: () => jump(Math.round(frame) - (e.shiftKey ? 25 : 1), e.repeat),
    arrowright: () => jump(Math.round(frame) + (e.shiftKey ? 25 : 1), e.repeat)
  }
  const run = actions[e.key.toLowerCase()]
  if (run) {
    e.preventDefault()
    run()
  }
})
reduced.addEventListener('change', event => {
  if (event.matches && playing) toggle()
})
document.addEventListener('visibilitychange', () => {
  last = 0
  refresh()
})
window.addEventListener('resize', measure)
state()
measure()

async function start() {
  if (!navigator.gpu) throw Error('This model needs WebGPU. Open the page in a WebGPU browser with graphics acceleration enabled.')
  if (!window.DecompressionStream) throw Error('This browser cannot decompress the embedded model.')
  const [gpu, raw] = await Promise.all([FoxStage.create(screen), unpack()])
  gpu.acquire(raw)
  if (gpu.n !== model.count || gpu.fc !== model.strands) throw Error('Incorrect model dimensions.')
  actor = gpu
  refresh()
}
start().catch(error)
