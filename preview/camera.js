// Orthographic framing in bind-space centimetres. Camera controls never
// modify the stored motion. Use the same sample for a seek and for playback.
const clamp = (x, a, b) => Math.min(b, Math.max(a, x))

function home(focus = 'body') {
  const head = model.type === 'head'
  const close = focus !== 'body'
  return {
    focus, yaw: head ? -.10 : model.number === 6 ? 1.02 : 1.265,
    pitch: head ? 0 : .052, zoom: head ? .98 : close ? 1.04 : 1.055,
    dx: head || close ? 0 : .014, dy: head ? 0 : close ? .024 : .033,
    orbitX: 0, orbitY: 0
  }
}

function trackedPoint(actor, frame, close) {
  const a = Math.floor(frame)
  const b = Math.min(actor.n - 1, a + 1)
  const stride = actor.extra.length / actor.n
  const t = frame - a
  const target = [0, 1, 2].map(axis => {
    const index = (close ? 3 : 0) + axis
    return actor.extra[a * stride + index] * (1 - t) + actor.extra[b * stride + index] * t
  })
  // Leave room for the chin during the two yawns.
  if (close) {
    const yawn = Math.max(0, 1 - Math.abs(frame - 132) / 18, 1 - Math.abs(frame - 1173) / 30)
    target[1] += 1.1 - 3.34 * yawn
  }
  return target
}

function framing(actor, frame, view, inset) {
  let {yaw, pitch, zoom, dx, dy, focus} = view
  const {w, h} = actor
  const head = model.type === 'head'
  const close = focus !== 'body'
  const eyes = focus === 'eyes'
  const {top, bottom, side} = inset
  const width = w * (1 - side * 2)
  const height = h * (1 - top - bottom)
  let target = head ? [0, frame === 3 ? -1.47 : 1.47, 0] : [0, 22.4, -4]
  if (model.animated) target = trackedPoint(actor, frame, close)

  if (close && !head) {
    actor.pose(frame)
    const [x, y, z] = actor.point(8, 0, 0, 1, 0)
    yaw = -Math.atan2(x, z) + view.orbitX
    pitch = clamp(Math.asin(clamp(y, -1, 1)) + .34 + view.orbitY, -1.51, 1.51)
    if (eyes) target = actor.point(8, 0, 36.24, 36.38)
    else if (!model.animated) {
      target = actor.point(8, 0, 36.3, 33.7)
      target[1] += 1.1
    }
  }

  const x = head ? 27 : eyes ? 11.5 : close ? 27 : 104
  const y = head ? 29 : eyes ? 5.8 : close ? 28 :
    Math.hypot(61.5 * Math.cos(pitch), 105 * Math.sin(pitch))
  const span = Math.max(x / width, y / height) * Math.min(w, h)
  return {
    frame, target, yaw, pitch, zoom, span,
    pan: [dx, dy + (bottom - top) * .5],
    clear: head, aperture: 0, pull: 0, exposure: head ? 1.276 : 1.05,
    sun: -.87, bg: 0, style: 0
  }
}
