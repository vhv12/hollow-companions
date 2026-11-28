import GLib from 'gi://GLib';
import * as PopupMenu from 'resource:///org/gnome/shell/ui/popupMenu.js';
import GhostDesk from './ghostDesk.js';

export default class HollowCompanions extends GhostDesk {
    _activityLayers() {
        this._character = this._settings.get_string('character');
        return super._activityLayers();
    }

    _createMenu() {
        super._createMenu();
        const _ = this.gettext.bind(this);
        const selector = new PopupMenu.PopupSubMenuMenuItem(_('Character'));
        const items = new Map();
        for (const [id, title] of [['ghost', _('Ghost')], ['hornet', _('Hornet')]]) {
            items.set(id, selector.menu.addAction(title, () => this._settings.set_string('character', id)));
        }
        this._menu.addMenuItem(selector, 0);
        const sync = () => {
            this._character = this._settings.get_string('character');
            for (const [id, item] of items)
                item.setOrnament(id === this._character ? PopupMenu.Ornament.DOT : PopupMenu.Ornament.NONE);
            this._render(Math.floor(GLib.get_monotonic_time() / 1000));
        };
        this._settings.connectObject('changed::character', sync, this._actor);
        sync();
    }
}
