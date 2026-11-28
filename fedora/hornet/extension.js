import Gio from 'gi://Gio';
import GhostDesk from './ghostDesk.js';

export default class HornetExtension extends GhostDesk {
    _syncInput() {
        if (!this._actor.mapped || !this._reactions) {
            super._syncInput();
            this._closePresence();
            return;
        }
        if (this._nameId) return;
        // A distinct bus connection gives each visible pet its own queued claim.
        // Closing either pet leaves the other one's claim intact. Keyboard events
        // still go only to Shell, using the shared subscription in GhostDesk.
        this._presence = Gio.DBusConnection.new_for_address_sync(
            Gio.dbus_address_get_for_bus_sync(Gio.BusType.SESSION, null),
            Gio.DBusConnectionFlags.AUTHENTICATION_CLIENT | Gio.DBusConnectionFlags.MESSAGE_BUS_CONNECTION,
            null, null);
        this._presence.set_exit_on_close(false);
        this._nameId = Gio.bus_own_name_on_connection(this._presence,
            'org.gnome.Shell.Extensions.GhostDesktop', Gio.BusNameOwnerFlags.NONE, null, null);
    }

    _closePresence() {
        this._presence?.close(null, null);
        this._presence = null;
    }

    disable() {
        super.disable();
        this._closePresence();
    }
}
