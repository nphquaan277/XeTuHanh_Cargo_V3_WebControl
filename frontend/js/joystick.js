/**
 * Smooth touch + pointer Virtual Joystick for 4WD Skid-Steer (vx, wz in [-1, 1]).
 */
class VirtualJoystick {
  constructor(canvas, onChange) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");
    this.onChange = onChange;
    this.radius = canvas.width * 0.42;
    this.knobRadius = canvas.width * 0.14;
    this.cx = canvas.width / 2;
    this.cy = canvas.height / 2;
    this.active = false;
    this.pointerId = null;
    this.vx = 0;
    this.wz = 0;

    this._bind();
    this.draw();
  }

  _bind() {
    this.canvas.addEventListener("pointerdown", (e) => {
      this.active = true;
      this.pointerId = e.pointerId;
      this.canvas.setPointerCapture(e.pointerId);
      this._updateFromEvent(e);
    });

    this.canvas.addEventListener("pointermove", (e) => {
      if (!this.active || e.pointerId !== this.pointerId) return;
      this._updateFromEvent(e);
    });

    const release = (e) => {
      if (!this.active || (e.pointerId !== undefined && e.pointerId !== this.pointerId)) return;
      this.active = false;
      this.pointerId = null;
      this.setVector(0, 0, true);
    };
    this.canvas.addEventListener("pointerup", release);
    this.canvas.addEventListener("pointercancel", release);
  }

  _updateFromEvent(e) {
    const rect = this.canvas.getBoundingClientRect();
    const scaleX = this.canvas.width / rect.width;
    const scaleY = this.canvas.height / rect.height;
    const dx = (e.clientX - rect.left) * scaleX - this.cx;
    const dy = (e.clientY - rect.top) * scaleY - this.cy;
    const dist = Math.hypot(dx, dy);
    const clamped = Math.min(dist, this.radius);
    const angle = Math.atan2(dy, dx);
    const nx = dist > 0 ? (Math.cos(angle) * clamped) / this.radius : 0;
    const ny = dist > 0 ? (Math.sin(angle) * clamped) / this.radius : 0;

    // Screen up (-ny) => +vx forward; Screen left (-nx) => +wz turn left
    const dead = 0.08;
    const vx = Math.abs(-ny) < dead ? 0 : Number((-ny).toFixed(2));
    const wz = Math.abs(-nx) < dead ? 0 : Number((-nx).toFixed(2));
    this.setVector(vx, wz, true);
  }

  setVector(vx, wz, emit = false) {
    this.vx = Math.max(-1, Math.min(1, vx));
    this.wz = Math.max(-1, Math.min(1, wz));
    this.draw();
    if (emit && this.onChange) {
      this.onChange(this.vx, this.wz);
    }
  }

  draw() {
    const ctx = this.ctx;
    const { cx, cy, radius, knobRadius } = this;
    ctx.clearRect(0, 0, this.canvas.width, this.canvas.height);

    // Concentric guide rings
    ctx.strokeStyle = "rgba(148, 163, 184, 0.22)";
    ctx.lineWidth = 1.5;
    for (const f of [0.5, 1.0]) {
      ctx.beginPath();
      ctx.arc(cx, cy, radius * f, 0, Math.PI * 2);
      ctx.stroke();
    }

    // Crosshairs
    ctx.beginPath();
    ctx.moveTo(cx - radius, cy);
    ctx.lineTo(cx + radius, cy);
    ctx.moveTo(cx, cy - radius);
    ctx.lineTo(cx, cy + radius);
    ctx.stroke();

    // Knob position
    const kx = cx - this.wz * radius;
    const ky = cy - this.vx * radius;

    // Vector line
    ctx.strokeStyle = "#38bdf8";
    ctx.lineWidth = 3;
    ctx.beginPath();
    ctx.moveTo(cx, cy);
    ctx.lineTo(kx, ky);
    ctx.stroke();

    // Knob circle
    const grad = ctx.createRadialGradient(kx - 4, ky - 4, 4, kx, ky, knobRadius);
    grad.addColorStop(0, "#67e8f9");
    grad.addColorStop(1, "#0284c7");
    ctx.fillStyle = grad;
    ctx.beginPath();
    ctx.arc(kx, ky, knobRadius, 0, Math.PI * 2);
    ctx.fill();
    ctx.strokeStyle = "#e0f2fe";
    ctx.lineWidth = 2;
    ctx.stroke();
  }
}
