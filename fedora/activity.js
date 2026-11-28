import {animation} from './sprites.js';

const IDLE_MS = 20_000;
const KEY_MS = 172;
const MOUSE_MS = 520;
const MOTION_MS = 144;
const CLICK_MS = 180;
const STEP_MS = 16;
const REACH_MS = animation.reachSteps * STEP_MS;

// The idle monitor reports activity. Cycle through illustrated keys during typing.
const TYPING_POSES = [
    [0, 33], [1, 24], [0, 19], [1, 35], [0, 44], [1, 37],
];

function recent(now, time, duration) {
    return now - time < duration;
}

function approach(current, target, amount) {
    return Math.max(current - amount, Math.min(target, current + amount));
}

function mousePixels(value) {
    return Math.sign(value) * Math.round(Math.abs(value) / STEP_MS);
}

export class Activity {
    reset(now, [x, y, buttons], idle) {
        this.started = this.lastActivity = this.animatedAt = now;
        this.inputTime = now - idle;
        this.pointer = [x, y, buttons];
        this.taps = [null, null];
        this.typingPose = 0;
        this.mouseTime = this.motionTime = -Infinity;
        this.clickTime = [-Infinity, -Infinity];
        this.targetX = this.targetY = this.mouseX = this.mouseY = this.reach = 0;
    }

    mouse(now, dx, dy, buttons) {
        this.lastActivity = this.mouseTime = now;
        if (dx || dy) {
            this.motionTime = now;
            this.targetX = Math.sign(dx) * animation.mouseX * STEP_MS;
            this.targetY = Math.sign(dy) * animation.mouseY * STEP_MS;
        }
        if (buttons & 1)
            this.clickTime[0] = now;
        if (buttons & 2)
            this.clickTime[1] = now;
    }

    sample(now, pointer, idle) {
        const [x, y, buttons] = pointer;
        const [oldX, oldY, oldButtons] = this.pointer;
        this.pointer = pointer;
        const inputTime = now - idle;
        // Idle time and the animation clock are read separately.
        const newInput = idle >= 0 && inputTime > this.inputTime + 4;
        if (newInput)
            this.inputTime = inputTime;

        if (x !== oldX || y !== oldY || buttons !== oldButtons) {
            this.mouse(now, x - oldX, y - oldY, buttons & ~oldButtons & 3);
        } else if (newInput) {
            this.keyboardActivity(now);
        }
    }

    tapStep(now, tap) {
        const age = now - tap.time;
        if (age >= KEY_MS)
            return 0;
        const step = age < 48 ? 1 + Math.floor(age / 12) : Math.ceil((KEY_MS - age) / 18);
        return Math.min(step, animation.tapSteps);
    }

    keyboardActivity(now) {
        const [hand, key] = TYPING_POSES[this.typingPose];
        this.typingPose = (this.typingPose + 1) % TYPING_POSES.length;
        this.taps[hand] = {key, time: now};
        this.lastActivity = now;
    }

    frame(now) {
        const step = Math.min(now - this.animatedAt, REACH_MS);
        this.animatedAt = now;
        const sleepTime = now - this.lastActivity - IDLE_MS;
        const buttons = this.heldButtons ?? 0;
        const asleep = sleepTime >= 0 && !buttons && !this.taps.some(tap => tap?.held);
        const tapSteps = this.taps.map(tap => tap && !asleep ? this.tapStep(now, tap) : 0);
        const taps = this.taps.map((tap, hand) => tapSteps[hand] ? tap : null);

        const motion = !asleep && (buttons || recent(now, this.mouseTime, MOUSE_MS));
        const onMouse = buttons || (motion && this.mouseTime >= (taps[1]?.time ?? -Infinity));
        const movingMouse = onMouse && this.reach === REACH_MS && recent(now, this.motionTime, MOTION_MS);
        const returnStep = !onMouse && taps[1] ? step * 3 : step;
        this.mouseX = approach(this.mouseX, movingMouse ? this.targetX : 0, returnStep);
        this.mouseY = approach(this.mouseY, movingMouse ? this.targetY : 0, returnStep);
        // The paw and mouse return to center together before the paw retracts.
        if (onMouse || (!this.mouseX && !this.mouseY))
            this.reach = approach(this.reach, onMouse ? REACH_MS : 0, returnStep);
        if (asleep)
            this.reach = this.mouseX = this.mouseY = 0;

        const reach = Math.round(this.reach / STEP_MS);
        const mouseX = mousePixels(this.mouseX);
        const mouseY = mousePixels(this.mouseY);
        const left = buttons & 1 || (motion && recent(now, this.clickTime[0], CLICK_MS));
        const right = buttons & 2 || (motion && recent(now, this.clickTime[1], CLICK_MS));
        const mouse = motion || reach ? left && right ? 'both' : left ? 'left' : right ? 'right' : 'active' : 'idle';

        let eyes = 'open';
        let headY = Number(reach >= animation.reachSteps / 2 || tapSteps.includes(animation.tapSteps));
        if (asleep) {
            eyes = 'sleep';
            const breath = sleepTime % 1920;
            headY = 2 + Math.floor(Math.min(breath, 1920 - breath) / 300);
        } else if ((now - this.started) % 4200 >= 4060) {
            eyes = 'blink';
        } else if (mouseX) {
            eyes = mouseX < 0 ? 'left' : 'right';
        }

        const headX = Math.trunc(mouseX / 2);
        const paws = ['left', 'right'].map((side, hand) => {
            if (asleep)
                return `paw_${side}_sleep`;
            if (hand === 1 && reach === animation.reachSteps)
                return `paw_mouse_${mouseX + animation.mouseX}_${mouseY + animation.mouseY}`;
            if (hand === 1 && reach)
                return `paw_mouse_reach_${reach}`;
            if (taps[hand])
                return `paw_key_${taps[hand].key}_${tapSteps[hand]}`;
            return `paw_${side}_rest`;
        });
        const dreams = asleep ? Math.floor(sleepTime / 380) % 4 : 3;
        return [
            [asleep ? 'tail_asleep' : 'tail_awake',
                animation.backFollowsHead ? headX : 0, animation.backFollowsHead ? headY : 0],
            ['body', 0, 0],
            ['desk', 0, 0],
            [taps[0] && `key_${taps[0].key}`, 0, 0],
            [taps[1] && `key_${taps[1].key}`, 0, 0],
            [`mouse_${mouse}`, mouseX, mouseY],
            [paws[0], 0, 0],
            [paws[1], 0, 0],
            ['head', headX, headY],
            [`eyes_${eyes}`, headX, headY],
            [dreams === 3 ? null : 'zzz', 0, -dreams * 3],
        ];
    }
}
