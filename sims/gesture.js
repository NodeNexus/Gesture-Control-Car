// Transmitter.ino and Receiver.ino: tilt to direction and speed, stop 500 ms after the last message.
import { clamp, drawCar, moveCar } from '../kit.js';
const DEAD_ZONE = 20, FULL_SPEED = 50, MIN_SPEED = 110, SIGNAL_LOST_MS = 500, WIDTH = 200, HEIGHT = 130;
const MOVES = { F: [1, 1], B: [-1, -1], L: [-1, 1], R: [1, -1], S: [0, 0] };

/** Degrees of tilt to a direction and a motor speed of 0 to 255, as the hand controller sends it. */
export function gesture(forward, left) {
  if (Math.max(Math.abs(forward), Math.abs(left)) < DEAD_ZONE) return ['S', 0];
  const speed = (tilt) => MIN_SPEED + Math.floor(clamp((Math.abs(tilt) - DEAD_ZONE) / (FULL_SPEED - DEAD_ZONE), 0, 1) * (255 - MIN_SPEED));
  if (Math.abs(forward) >= Math.abs(left)) return [forward > 0 ? 'F' : 'B', speed(forward)];
  return [left > 0 ? 'L' : 'R', speed(left)];
}

export default {
  speed: 1,
  longestStep: 20,
  note: 'Drag the hand in the small square, or use the arrow keys on it. Switch the radio off while the car is moving.',
  controls: [{ type: 'switch', id: 'radio', label: 'Radio signal', value: true }],
  create: () => ({ car: { x: 100, y: 80, angle: 0.4 }, forward: 0, side: 0, direction: 'S', motor: 0, last: 0, nextSend: 0, trail: [], log: [] }),
  step(s, c, dt, now) {
    if (now >= s.nextSend) {
      s.nextSend = now + 100;
      if (c.radio) {
        const [direction, motor] = gesture(s.forward, s.side);
        if (direction !== s.direction) s.log.push(direction);
        [s.direction, s.motor, s.last] = [direction, motor, now];
      }
    }
    if (s.direction !== 'S' && now - s.last > SIGNAL_LOST_MS) { s.log.push('Signal lost. Stopped.'); s.direction = 'S'; s.motor = 0; }
    const pace = s.motor / 255 * 75, [left, right] = MOVES[s.direction];
    const turn = left === right ? 1 : 0.55;
    moveCar(s.car, left * pace * turn, right * pace * turn, dt);
    s.car.x = clamp(s.car.x, 12, WIDTH - 12);
    s.car.y = clamp(s.car.y, 12, HEIGHT - 12);
    const end = s.trail.at(-1);
    if (!end || Math.hypot(end[0] - s.car.x, end[1] - s.car.y) > 2) s.trail = [...s.trail, [s.car.x, s.car.y]].slice(-160);
  },
  outputs: (s) => [['Direction', { F: 'forward', B: 'backward', L: 'left', R: 'right', S: 'stop' }[s.direction]], ['Motor speed', `${Math.round(s.motor / 2.55)}%`]],
  mount(stage, { floor, el, serial }, s) {
    const hand = el('div', { className: 'pad', tabIndex: 0, role: 'application', ariaLabel: 'Tilt of the hand. Drag, or use the arrow keys.' }, el('i'), el('span', {}, 'level'));
    const dot = hand.firstChild;
    const view = floor(stage, WIDTH, HEIGHT, 'The car seen from above');
    view.canvas.after(hand);
    stage.classList.add('short-serial');
    const print = serial(stage, { title: 'Serial Monitor, car' });
    const drag = (event) => {
      const box = hand.getBoundingClientRect();
      s.side = -clamp(((event.clientX - box.left) / box.width - 0.5) * 2, -1, 1) * 60;
      s.forward = -clamp(((event.clientY - box.top) / box.height - 0.5) * 2, -1, 1) * 60;
    };
    const level = () => { s.side = s.forward = 0; };
    hand.onpointerdown = (event) => { hand.setPointerCapture(event.pointerId); hand.onpointermove = drag; drag(event); };
    hand.onpointerup = hand.onpointercancel = () => { hand.onpointermove = null; level(); };
    hand.onkeydown = (event) => {
      const move = { ArrowUp: [40, 0], ArrowDown: [-40, 0], ArrowLeft: [0, 40], ArrowRight: [0, -40] }[event.key];
      if (move) { event.preventDefault(); [s.forward, s.side] = move; }
    };
    hand.onkeyup = hand.onblur = level;
    return () => {
      while (s.log.length) print(s.log.shift());
      dot.style.transform = `translate(${-s.side / 60 * 50}cqw, ${-s.forward / 60 * 50}cqw)`;
      view.draw((g) => {
        g.strokeStyle = '#dfe1e5';
        g.lineWidth = 1.4;
        g.beginPath();
        s.trail.forEach(([x, y], i) => (i ? g.lineTo(x, y) : g.moveTo(x, y)));
        g.stroke();
        const [left, right] = MOVES[s.direction];
        drawCar(g, s.car, { size: 1.15, left, right });
      });
    };
  },
};
