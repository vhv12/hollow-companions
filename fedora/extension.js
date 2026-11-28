import Clutter from 'gi://Clutter';
import Cogl from 'gi://Cogl';
import GdkPixbuf from 'gi://GdkPixbuf';
import GLib from 'gi://GLib';
import Mtk from 'gi://Mtk';
import St from 'gi://St';

import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import * as PopupMenu from 'resource:///org/gnome/shell/ui/popupMenu.js';

import {Activity} from './activity.js';
import {sprites} from './sprites.js';

const WIDTH = 300;
const HEIGHT = 254;
const EDGE_MARGIN = 12;
const SIZES = [224, WIDTH, 380];
const SAMPLE_MS = 16;

function now() {
    return Math.floor(GLib.get_monotonic_time() / 1000);
}

function pointer() {
    const [x, y, mask] = global.get_pointer();
    const buttons = Number(Boolean(mask & Clutter.ModifierType.BUTTON1_MASK)) |
        (Number(Boolean(mask & Clutter.ModifierType.BUTTON3_MASK)) << 1) |
        (Number(Boolean(mask & Clutter.ModifierType.BUTTON2_MASK)) << 2);
    return [x, y, buttons];
}

function fit(value, start, span, length) {
    return Math.round(Math.max(start, Math.min(value, start + span - length)));
}

export default class MisoExtension extends Extension {
    enable() {
        this._settings = this.getSettings();
        const [placed, size, x, y] = this._settings.get_value('placement').deepUnpack();
        this._size = size >= 0 && size < SIZES.length ? size : 1;
        this._position = placed ? [x, y] : null;
        this._ghost = ['ghost-desktop@nas', 'hornet-desktop@nas'].includes(this.uuid);
        this._reactions = this._ghost ? this._settings.get_boolean('reactions') : true;
        this._idle = global.backend.get_core_idle_monitor();
        this._coglContext = global.stage.get_context().get_backend().get_cogl_context();
        this._activity = new Activity();
        this._images = new Map();
        this._actor = new St.Widget({width: WIDTH, height: HEIGHT, visible: false});
        this._layers = this._activityLayers();
        this._render(now());
        this._headHit = this._hitArea(79, 62, 125, 115);
        this._hitArea(34, 178, 226, 49);
        this._createMenu();
        this._setScale();
        Main.layoutManager.addChrome(this._actor);

        Main.layoutManager.connectObject('monitors-changed', () => this._updatePlacement(), this._actor);
        global.display.connectObject(
            'workareas-changed', () => this._updatePlacement(),
            'in-fullscreen-changed', () => this._updateVisibility(), this._actor);
        Main.overview.connectObject(
            'showing', () => this._updateVisibility(),
            'hidden', () => this._updateVisibility(), this._actor);
        Main.sessionMode.connectObject('updated', () => this._updateVisibility(), this._actor);
        this._actor.connect('notify::mapped', () => this._updateTimer());
        // Shell destroys its UI tree before it finishes the logout main loop.
        this._actor.connect('destroy', () => this._stopTimer());
        this._updatePlacement();
    }

    disable() {
        this._stopTimer();
        this._finishDrag();
        this._menu?.destroy();
        this._actor?.destroy();
        this._actor = this._headHit = this._menu = this._layers = this._images = null;
        this._settings = this._idle = this._coglContext = this._activity = null;
    }

    _activityLayers() {
        this._resetActivity();
        return this._activity.frame(now()).map(() => {
            const actor = new Clutter.Actor({visible: false});
            this._actor.add_child(actor);
            return {actor, name: null, dx: 0, dy: 0, angle: 0};
        });
    }

    _resetActivity() {
        const position = pointer();
        if (!this._reactions)
            position[2] = 0;
        this._activity.reset(now(), position, Math.max(0, this._idle.get_idletime()));
    }

    _image(name) {
        if (!this._images.has(name)) {
            const pixbuf = GdkPixbuf.Pixbuf.new_from_file(`${this.path}/sprites/${name}.png`);
            const width = pixbuf.get_width();
            const height = pixbuf.get_height();
            const content = St.ImageContent.new_with_preferred_size(width, height);
            content.set_data(this._coglContext, pixbuf.get_pixels(), Cogl.PixelFormat.RGBA_8888,
                width, height, pixbuf.get_rowstride());
            this._images.set(name, {content, width, height});
        }
        return this._images.get(name);
    }

    _render(time) {
        const frame = this._activity.frame(time);
        frame.forEach(([name, dx, dy, angle = 0], i) => {
            const rotating = this._ghost && (name === 'head' || name?.startsWith('eyes_'));
            if (name && this._character === 'hornet' && Object.hasOwn(sprites, `hornet_${name}`))
                name = `hornet_${name}`;
            const layer = this._layers[i];
            if (layer.name === name && layer.dx === dx && layer.dy === dy && layer.angle === angle)
                return;
            if (name) {
                const [x, y] = sprites[name];
                if (layer.name !== name) {
                    const {content, width, height} = this._image(name);
                    layer.actor.set_content(content);
                    layer.actor.set_size(width, height);
                    if (rotating) {
                        // Both cropped images turn around the same point at the collar.
                        layer.actor.set_pivot_point((139 - x) / width, (145 - y) / height);
                    }
                }
                if (layer.angle !== angle)
                    layer.actor.rotation_angle_z = angle;
                layer.actor.set_position(x + dx, y + dy);
                layer.actor.show();
            } else {
                layer.actor.hide();
            }
            layer.name = name;
            layer.dx = dx;
            layer.dy = dy;
            layer.angle = angle;
        });
    }

    _updateTimer() {
        if (!this._actor.mapped) {
            this._stopTimer();
            return;
        }
        if (this._timer)
            return;
        this._resetActivity();
        this._render(now());
        this._scheduleTimer(SAMPLE_MS);
    }

    _scheduleTimer(delay) {
        this._timerDelay = delay;
        this._timer = GLib.timeout_add(GLib.PRIORITY_DEFAULT, delay, () => {
            const time = now();
            if (this._reactions) {
                const position = pointer();
                if (this._ghost && this._position) {
                    const [x, y] = this._position;
                    const localX = (position[0] - x) / this._scale;
                    const localY = (position[1] - y) / this._scale;
                    this._activity.look(Math.tanh((localX - 139) / 170), Math.tanh((localY - 108) / 140));
                }
                this._activity.sample(time, position, this._idle.get_idletime());
            }
            this._render(time);
            const nextDelay = this._ghost ? this._activity.interval(time) : SAMPLE_MS;
            if (nextDelay !== delay) {
                this._scheduleTimer(nextDelay);
                return GLib.SOURCE_REMOVE;
            }
            return GLib.SOURCE_CONTINUE;
        });
    }

    _stopTimer() {
        if (this._timer)
            GLib.source_remove(this._timer);
        this._timer = 0;
    }

    _setScale() {
        this._scale = SIZES[this._size] / WIDTH;
        this._actor.set_scale(this._scale, this._scale);
    }

    _fitPosition(x, y) {
        const width = Math.ceil(WIDTH * this._scale);
        const height = Math.ceil(HEIGHT * this._scale);
        const rect = new Mtk.Rectangle({x: Math.round(x), y: Math.round(y), width, height});
        this._monitor = global.display.get_monitor_index_for_rect(rect);
        const area = Main.layoutManager.getWorkAreaForMonitor(this._monitor);
        this._position = [fit(x, area.x, area.width, width), fit(y, area.y, area.height, height)];
        this._actor.set_position(...this._position);
        this._updateVisibility();
    }

    _defaultPosition(area) {
        const x = this.metadata['default-corner'] === 'bottom-left' ? area.x + EDGE_MARGIN
            : area.x + area.width - WIDTH * this._scale - EDGE_MARGIN;
        return [x, area.y + area.height - HEIGHT * this._scale];
    }

    _updatePlacement() {
        const primary = Main.layoutManager.primaryMonitor;
        if (!primary) {
            this._actor.hide();
            return;
        }
        const area = Main.layoutManager.getWorkAreaForMonitor(primary.index);
        const position = this._position ?? this._defaultPosition(area);
        this._fitPosition(...position);
    }

    _updateVisibility() {
        const monitor = Main.layoutManager.monitors[this._monitor];
        const visible = Boolean(monitor && Main.sessionMode.hasWindows &&
            !Main.overview.visible && !monitor.inFullscreen);
        if (!visible) {
            this._finishDrag();
            this._menu.close();
        }
        this._actor.visible = visible;
    }

    _savePosition() {
        this._settings.set_value('placement',
            new GLib.Variant('(biii)', [true, this._size, ...this._position]));
    }

    _hitArea(x, y, width, height) {
        const actor = new Clutter.Actor({x, y, width, height, reactive: true});
        this._actor.add_child(actor);
        actor.connect('button-press-event', (_actor, event) => {
            const button = event.get_button();
            if (button !== 1 && button !== 3)
                return Clutter.EVENT_PROPAGATE;
            if (this._reactions)
                this._activity.mouse(now(), 0, 0, button === 1 ? 1 : 2);
            if (button === 1) {
                const [px, py] = event.get_coords();
                const [ax, ay] = this._position;
                this._drag = {grab: global.stage.grab(actor), offset: [px - ax, py - ay]};
            }
            return Clutter.EVENT_STOP;
        });
        actor.connect('motion-event', (_actor, event) => {
            if (!this._drag)
                return Clutter.EVENT_PROPAGATE;
            const [px, py] = event.get_coords();
            const [dx, dy] = this._drag.offset;
            this._fitPosition(px - dx, py - dy);
            return Clutter.EVENT_STOP;
        });
        actor.connect('button-release-event', (_actor, event) => {
            if (event.get_button() === 1) {
                this._finishDrag();
                return Clutter.EVENT_STOP;
            }
            if (event.get_button() === 3 && !this._drag) {
                this._menu.open();
                return Clutter.EVENT_STOP;
            }
            return Clutter.EVENT_PROPAGATE;
        });
        return actor;
    }

    _finishDrag() {
        if (this._drag) {
            this._drag.grab.dismiss();
            this._drag = null;
            this._savePosition();
        }
    }

    _createMenu() {
        const _ = this.gettext.bind(this);
        this._menu = new PopupMenu.PopupMenu(this._actor, 0.5, St.Side.BOTTOM);
        Main.uiGroup.add_child(this._menu.actor);
        this._menu.actor.hide();
        const manager = new PopupMenu.PopupMenuManager(this);
        manager.addMenu(this._menu);

        const reactions = new PopupMenu.PopupSwitchMenuItem(_('React to keyboard and mouse'), this._reactions);
        reactions.connect('toggled', (_item, enabled) => {
            this._reactions = enabled;
            if (this._ghost)
                this._settings.set_boolean('reactions', enabled);
            this._resetActivity();
            this._render(now());
        });
        this._menu.addMenuItem(reactions);

        const sizes = new PopupMenu.PopupSubMenuMenuItem(_('Size'));
        this._menu.addMenuItem(sizes);
        const choices = [_('Small'), _('Medium'), _('Large')].map((label, size) => {
            const item = sizes.menu.addAction(label, () => {
                const [x, y] = this._position;
                const previous = this._scale;
                this._size = size;
                this._setScale();
                const offset = previous - this._scale;
                this._fitPosition(x + offset * WIDTH, y + offset * HEIGHT);
                this._savePosition();
                choices.forEach((choice, i) =>
                    choice.setOrnament(i === size ? PopupMenu.Ornament.DOT : PopupMenu.Ornament.NONE));
            });
            item.setOrnament(size === this._size ? PopupMenu.Ornament.DOT : PopupMenu.Ornament.NONE);
            return item;
        });

        this._menu.addAction(_('Reset position'), () => {
            this._position = null;
            this._updatePlacement();
            if (this._position)
                this._savePosition();
        });
        const credit = this.metadata['artwork-credit'];
        if (credit) {
            const about = new PopupMenu.PopupSubMenuMenuItem(_('Artwork credits'));
            about.menu.addMenuItem(new PopupMenu.PopupMenuItem(credit, {reactive: false}));
            if (this.metadata['gettext-domain'] === 'miku-desktop') {
                about.menu.addMenuItem(new PopupMenu.PopupMenuItem('CC BY-NC 3.0 · piapro.net/license',
                    {reactive: false}));
            }
            this._menu.addMenuItem(about);
        }
        this._menu.addMenuItem(new PopupMenu.PopupSeparatorMenuItem());
        const quit = this.metadata['gettext-domain'] === 'hollow-companions' ? _('Quit companion') :
            this.uuid === 'hornet-desktop@nas' ? _('Quit Hornet') : this._ghost ? _('Quit Ghost') :
            this.metadata['gettext-domain'] === 'miku-desktop' ? _('Quit Miku') : _('Quit Miso');
        this._menu.addAction(quit, () => Main.extensionManager.disableExtension(this.uuid));
    }
}
