import {Activity as DeskActivity} from './baseActivity.js';
import {animation} from './sprites.js';

const SHOULDERS = [118, 170];
const SHOULDER_Y = 154;
const REST = [[111, 182], [177, 182]];
const UPPER = 24;
const LOWER = 24;
const REACH = UPPER + LOWER;
const KEYS = animation.keys.map(([x, y, w, h]) => [x + w / 2, y + h / 2]);
export const SLEEVE_LAYER = 6;
export const HEAD_LAYER = 7;

// Linux physical key positions are the same with the Arabic and US layouts.
function keyboardCell(code) {
    if (code >= 2 && code <= 13) return code - 1;
    if (code >= 16 && code <= 27) return 15 + code - 16;
    if (code >= 30 && code <= 40) return 29 + code - 30;
    if (code >= 44 && code <= 53) return 43 + code - 44;
    switch (code) {
    case 41: return 0;              // Grave / thal
    case 14: return 13;             // Backspace
    case 15: return 14;             // Tab
    case 43: return 27;             // Backslash
    case 58: return 28;             // Caps Lock
    case 28: case 96: return 41;    // Enter, keypad Enter
    case 42: return 42;             // Left Shift
    case 54: return 54;             // Right Shift
    case 57: return 56;             // Space
    default: return null;
    }
}

function clamp(value, min, max) {
    return Math.max(min, Math.min(max, value));
}

function follow(current, target, elapsed, decay) {
    const result = target + (current - target) * Math.exp(-elapsed / decay);
    return Math.abs(target - result) < 0.12 ? target : result;
}

function solveArm(side, bodyX, bodyY, grip) {
    const sx = SHOULDERS[side] + bodyX;
    const sy = SHOULDER_Y + bodyY;
    const vx = grip[0] - sx;
    const vy = grip[1] - sy;
    const distance = Math.hypot(vx, vy);
    const ux = distance ? vx / distance : 0;
    const uy = distance ? vy / distance : 1;
    // During a fast change of target the hand waits for the moving shoulder.
    const d = clamp(distance, LOWER - UPPER + 0.01, REACH - 0.01);
    const along = (UPPER ** 2 - LOWER ** 2 + d ** 2) / (2 * d);
    const across = Math.sqrt(Math.max(0, UPPER ** 2 - along ** 2)) * (side ? -1 : 1);
    return [sx, sy, sx + along * ux - across * uy, sy + along * uy + across * ux,
        sx + d * ux, sy + d * uy];
}

export class Activity extends DeskActivity {
    reset(time, pointer, idle) {
        super.reset(time, pointer, idle);
        this.heldButtons = pointer[2];
        this.held = [new Map(), new Map()];
        this.bodyX = this.bodyY = this.turnX = this.turnY = this.roll = 0;
        this.lookX = this.lookY = 0;
        this.grips = REST.map(point => [...point]);
        this.typingSince = -Infinity;
        this.attention = 'pointer';
        this.lastKeyX = 139;
        this.labels = [null, null];
    }

    look(x, y) {
        this.lookX = clamp(x, -1, 1);
        this.lookY = clamp(y, -1, 1);
    }

    mouse(time, dx, dy, buttons) {
        super.mouse(time, dx, dy, buttons);
        if (dx || dy || buttons)
            this.attention = 'pointer';
    }

    key(time, code, pressed, glyph = '') {
        const cell = keyboardCell(code);
        if (cell === null) return;
        const side = Number(KEYS[cell][0] >= 145);
        const held = this.held[side];
        if (pressed) {
            this.lastActivity = time;
            if (held.has(code)) return;
            const tap = {key: cell, glyph, held: true, until: time + 140};
            held.set(code, tap);
            this.taps[side] = tap;
            this.attention = 'keys';
            this.lastKeyX = KEYS[cell][0];
            this.typingSince = time;
        } else {
            const tap = held.get(code);
            if (!tap) return;
            this.lastActivity = time;
            held.delete(code);
            tap.held = false;
            tap.until = Math.max(tap.until, time + 48);
            if (tap === this.taps[side] && held.size) {
                this.taps[side] = Array.from(held.values()).at(-1);
                this.lastKeyX = KEYS[this.taps[side].key][0];
            }
        }
    }

    clearKeys() {
        this.held.forEach(keys => keys.clear());
        this.taps = [null, null];
        this.labels = [null, null];
        this.typingSince = -Infinity;
        if (this.attention === 'keys') this.attention = 'rest';
    }

    keyboardActivity(time) {
        // The idle clock can wake the character, but cannot identify a key.
        this.lastActivity = time;
    }

    sample(time, pointer, idle) {
        this.heldButtons = pointer[2];
        super.sample(time, pointer, idle);
    }

    interval(time) {
        return time - this.lastActivity < 950 ? 16 : 80;
    }

    frame(time) {
        const dt = Math.max(0, time - this.animatedAt);
        this.animatedAt = time;
        const age = time - this.started;
        const sleepAge = time - this.lastActivity - 20_000;
        const asleep = sleepAge >= 0 && !this.heldButtons && !this.held.some(keys => keys.size);
        const targets = [null, null];
        const lights = [null, null];
        for (let side = 0; side < 2; side++) {
            const tap = this.taps[side];
            if (tap && !tap.held && time >= tap.until) this.taps[side] = null;
            this.labels[side] = null;
            if (!this.taps[side] || asleep) continue;
            const [x, y] = KEYS[tap.key];
            targets[side] = [x, y];
            lights[side] = `key_${tap.key}`;
            if (tap.glyph) this.labels[side] = [tap.glyph, x, y];
        }

        const mouseRecent = time - this.mouseTime < 430;
        const mouseHeld = this.heldButtons !== 0;
        const onMouse = !asleep && (mouseHeld || (mouseRecent && (!targets[1] || this.attention === 'pointer')));
        const moving = onMouse && time - this.motionTime < 160;
        this.mouseX = follow(this.mouseX, moving ? this.targetX / 28 : 0, dt, 50);
        this.mouseY = follow(this.mouseY, moving ? this.targetY / 28 : 0, dt, 50);
        const mx = Math.round(this.mouseX);
        const my = Math.round(this.mouseY);
        const left = Boolean(this.heldButtons & 1) || time - this.clickTime[0] < 160;
        const right = Boolean(this.heldButtons & 2) || time - this.clickTime[1] < 160;
        if (onMouse) {
            const buttonX = left === right ? 0 : left ? -3 : 3;
            targets[1] = [200 + mx + buttonX * .56, 185 + my + Number(left || right)];
        }

        const bx = onMouse ? 2.5 : targets.some(Boolean) ? clamp((this.lastKeyX - 139) * .05, -2.5, 2.5) : 0;
        const by = targets.some(Boolean) ? 1 : 0;
        this.bodyX = follow(this.bodyX, bx, dt, targets.some(Boolean) ? 34 : 75);
        this.bodyY = follow(this.bodyY, by, dt, 40);
        this.arms = this.grips.map((point, side) => {
            const rest = REST[side];
            const target = targets[side] ?? [
                rest[0] + this.bodyX + (asleep ? (side ? 3 : -3) : 0),
                rest[1] + this.bodyY + (asleep ? 2 : 0)];
            point[0] = follow(point[0], target[0], dt, 24);
            point[1] = follow(point[1], target[1], dt, 24);
            return solveArm(side, this.bodyX, this.bodyY, point);
        });

        const writing = this.attention === 'keys' &&
            (lights.some(Boolean) || time - this.typingSince < 340);
        let aimX = 0, aimY = 0, aimRoll = 0;
        if (writing) {
            aimX = clamp((this.lastKeyX - (139 + this.bodyX)) / 90, -1, 1);
            aimY = 1;
            if (this.tiltWhileTyping) aimRoll = 2 * aimX;
        } else if (!asleep && this.attention === 'pointer') {
            aimX = this.lookX;
            aimY = this.lookY;
            aimRoll = 3.5 * aimX;
        }
        this.turnX = follow(this.turnX, aimX, dt, 85);
        this.turnY = follow(this.turnY, aimY, dt, 85);
        this.roll = follow(this.roll, asleep ? -3 : aimRoll, dt, writing && !this.tiltWhileTyping ? 32 : 85);
        const breath = (1 - Math.cos(age * Math.PI * 2 / 2600)) / 2;
        const hx = this.bodyX + Math.round(3 * this.turnX);
        const hy = this.bodyY + Math.round(2.8 * this.turnY + breath + (asleep ? 2 : 0));
        const angle = Math.round(this.roll * 4) / 4;
        const eyes = asleep ? 'sleep' : this.turnX < -0.26 ? 'left' : this.turnX > 0.26 ? 'right' : 'open';
        const mouse = left && right ? 'both' : left ? 'left' : right ? 'right' : onMouse ? 'active' : 'idle';
        const dreams = asleep ? Math.floor(sleepAge / 380) % 4 : 3;
        return [
            ['back', this.bodyX, this.bodyY],
            ['body', this.bodyX, this.bodyY], [this.arabic ? 'desk_ar' : 'desk', 0, 0],
            [lights[0], 0, 0], [lights[1], 0, 0], [`mouse_${mouse}`, mx, my],
            ['sleeves', this.bodyX, this.bodyY], ['head', hx, hy, angle], [`eyes_${eyes}`, hx, hy, angle],
            [dreams === 3 ? null : 'zzz', this.bodyX, this.bodyY - dreams * 3],
        ];
    }
}
