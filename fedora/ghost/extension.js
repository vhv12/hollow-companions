import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import Pango from 'gi://Pango';
import St from 'gi://St';

import * as IBusManager from 'resource:///org/gnome/shell/misc/ibusManager.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import * as PopupMenu from 'resource:///org/gnome/shell/ui/popupMenu.js';
import * as Keyboard from 'resource:///org/gnome/shell/ui/status/keyboard.js';
import DeskExtension from './deskExtension.js';
import {Arms} from './arms.js';
import {HEAD_LAYER, SLEEVE_LAYER} from './activity.js';

const DISPLAY_NAME = 'org.gnome.Shell.Extensions.GhostDesktop';
const INPUT_INTERFACE = DISPLAY_NAME + '.Input';
const INPUT_PATH = '/org/gnome/Shell/Extensions/GhostDesktop/Input';
const INPUT_SENDER = DISPLAY_NAME + '.Keyboard';

function glyph(value) {
    if (typeof value === 'number')
        value = value > 0 && value <= 0x10ffff ? String.fromCodePoint(value) : '';
    return typeof value === 'string' && /^[\p{L}\p{N}\p{P}\p{S}\p{M}]$/u.test(value) ? value : '';
}

export default class GhostExtension extends DeskExtension {
    enable() {
        this._sources = Keyboard.getInputSourceManager();
        this._nameId = this._selectIdle = 0;
        this._pendingSource = null;
        super.enable();
        this._sourceChanged();
        this._sources.connectObject('current-source-changed', () => this._sourceChanged(),
            'sources-changed', () => this._selectPending(), this._actor);
        const clear = () => this._activity.clearKeys();
        global.stage.connectObject('captured-event', (_stage, event) => {
            const type = event.type();
            if ((type === Clutter.EventType.KEY_PRESS || type === Clutter.EventType.KEY_RELEASE) && this._acceptKeys()) {
                const code = event.get_event_code() || event.get_key_code() - 8;
                this._stroke(code, type === Clutter.EventType.KEY_PRESS, glyph(event.get_key_unicode()));
            }
            return Clutter.EVENT_PROPAGATE;
        }, 'notify::key-focus', clear, this._actor);
        global.display.connectObject('notify::focus-window', clear, this._actor);
        const input = Main.inputMethod;
        input.connectObject('notify::content-purpose', () => {
            if (!this._acceptKeys()) clear();
        }, 'notify::content-hints', () => {
            if (!this._acceptKeys()) clear();
        }, this._actor);
        this._signal = Gio.DBus.session.signal_subscribe(INPUT_SENDER, INPUT_INTERFACE, null, INPUT_PATH,
            null, Gio.DBusSignalFlags.NONE, (_bus, _sender, _path, _iface, name, params) => {
                if (name === 'Clear') {
                    clear();
                } else if (name === 'Key' && this._acceptKeys() && params.is_of_type(new GLib.VariantType('(uub)'))) {
                    const [code, symbol, pressed] = params.deepUnpack();
                    this._stroke(code, pressed, glyph(symbol));
                }
            });
        this._actor.connect('notify::mapped', () => this._syncInput());
        this._settings.connectObject('changed::reactions', () => this._syncInput(), this._actor);
        this._actor.connect('destroy', () => {
            if (this._nameId) Gio.bus_unown_name(this._nameId);
            if (this._signal) Gio.DBus.session.signal_unsubscribe(this._signal);
            if (this._selectIdle) GLib.source_remove(this._selectIdle);
            this._nameId = this._signal = this._selectIdle = 0;
        });
        this._syncInput();
    }

    disable() {
        super.disable();
        this._arms = this._labels = this._sources = this._pendingSource = null;
    }

    _acceptKeys() {
        if (!this._actor.mapped || !this._reactions || Main.sessionMode.isLocked || Main.modalCount > 0)
            return false;
        const focus = global.stage.get_key_focus();
        const input = Main.inputMethod;
        return !(focus instanceof Clutter.Text && focus.get_password_char()) &&
            input.content_purpose !== Clutter.InputContentPurpose.PASSWORD &&
            !(input.content_hints & (Clutter.InputContentHintFlags.HIDDEN_TEXT |
                Clutter.InputContentHintFlags.SENSITIVE_DATA));
    }

    _stroke(code, pressed, letter) {
        this._activity.key(Math.floor(GLib.get_monotonic_time() / 1000), code, pressed, letter);
        if (this._timer && this._timerDelay > 16) {
            this._stopTimer();
            this._scheduleTimer(16);
        }
    }

    _syncInput() {
        const enabled = this._actor.mapped && this._reactions;
        if (enabled && !this._nameId) {
            this._nameId = Gio.bus_own_name_on_connection(Gio.DBus.session, DISPLAY_NAME,
                Gio.BusNameOwnerFlags.NONE, null, null);
        } else if (!enabled && this._nameId) {
            Gio.bus_unown_name(this._nameId);
            this._nameId = 0;
            this._activity.clearKeys();
        }
    }

    _activityLayers() {
        const layers = super._activityLayers();
        this._arms = new Arms();
        this._actor.insert_child_below(this._arms.actor, layers[SLEEVE_LAYER].actor);
        this._labels = [0, 1].map(() => {
            const label = new St.Label({
                width: 24, height: 22, reactive: false, visible: false,
                style: 'font-size: 13px; font-weight: bold; color: #edfaf7; background-color: #25364a; ' +
                    'border: 1px solid #91d9d2; border-radius: 5px; text-align: center;',
            });
            label.clutter_text.set_line_alignment(Pango.Alignment.CENTER);
            this._actor.add_child(label);
            return label;
        });
        return layers;
    }

    _render(time) {
        super._render(time);
        this._arms.update(this._activity.arms);
        const head = this._layers[HEAD_LAYER];
        this._headHit?.set_position(79 + head.dx, 62 + head.dy);
        const caps = this._activity.labels;
        const spread = caps[0] && caps[1] ? Math.max(0, 26 - (caps[1][1] - caps[0][1])) / 2 : 0;
        this._labels.forEach((label, side) => {
            const cap = caps[side];
            if (cap) {
                if (label.text !== cap[0]) {
                    label.text = cap[0];
                    // Center the ink: Arabic and Latin have different ascenders.
                    const [ink] = label.clutter_text.get_layout().get_pixel_extents();
                    label.clutter_text.translation_y = Math.round((20 - ink.height) / 2 - ink.y);
                }
                label.set_position(Math.round(cap[1] - 12 + (side ? spread : -spread)), Math.round(cap[2] - 30));
                label.show();
            } else {
                if (label.text) label.text = '';
                label.hide();
            }
        });
    }

    _sourceChanged() {
        this._activity.clearKeys();
        const source = this._sources.currentSource;
        this._activity.arabic = source?.xkbId?.split('+')[0] === 'ara';
    }

    _createMenu() {
        super._createMenu();
        const _ = this.gettext.bind(this);
        const layouts = new PopupMenu.PopupSubMenuMenuItem(_('Match keys inside apps'));
        for (const [label, id] of [[_('Arabic'), 'ghost-desktop-ara'], [_('English (US)'), 'ghost-desktop-us']])
            layouts.menu.addAction(label, () => this._chooseSource(id));
        this._menu.addMenuItem(layouts, 1);
        this._activity.tiltWhileTyping = this._settings.get_boolean('typing-tilt');
        const tilt = new PopupMenu.PopupSwitchMenuItem(_('Tilt head while typing'), this._activity.tiltWhileTyping);
        tilt.connect('toggled', (_item, enabled) => {
            this._activity.tiltWhileTyping = enabled;
            this._settings.set_boolean('typing-tilt', enabled);
        });
        this._menu.addMenuItem(tilt, 2);
    }

    _chooseSource(id) {
        const existing = Object.values(this._sources.inputSources).find(s => s.type === 'ibus' && s.id === id);
        if (existing) {
            existing.activate(true);
            return;
        }
        if (!IBusManager.getIBusManager().getEngineDesc(id)) {
            Main.notify(this.metadata.name, this.gettext('Sign out and back in to load the Ghost keyboard layouts.'));
            return;
        }
        const settings = new Gio.Settings({schema_id: 'org.gnome.desktop.input-sources'});
        const sources = settings.get_value('sources').deepUnpack();
        this._pendingSource = id;
        if (!sources.some(([type, name]) => type === 'ibus' && name === id)) {
            sources.push(['ibus', id]);
            settings.set_value('sources', new GLib.Variant('a(ss)', sources));
        }
        this._selectPending();
    }

    _selectPending() {
        if (!this._pendingSource || this._selectIdle) return;
        // Source enumeration restores its previous selection before returning.
        this._selectIdle = GLib.idle_add(GLib.PRIORITY_DEFAULT_IDLE, () => {
            this._selectIdle = 0;
            const source = Object.values(this._sources.inputSources)
                .find(s => s.type === 'ibus' && s.id === this._pendingSource);
            if (source) {
                this._pendingSource = null;
                source.activate(true);
            }
            return GLib.SOURCE_REMOVE;
        });
    }
}
