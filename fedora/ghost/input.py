#!/usr/bin/python3
"""The two explicitly selected Ghost keyboard layouts use IBus's compose engine."""

import gi

gi.require_version('IBus', '1.0')
from gi.repository import Gio, GLib, IBus

DISPLAY_NAME = 'org.gnome.Shell.Extensions.GhostDesktop'
ENGINE_NAME = 'org.freedesktop.IBus.GhostDesktop'
PATH = '/org/gnome/Shell/Extensions/GhostDesktop/Input'
INTERFACE = 'org.gnome.Shell.Extensions.GhostDesktop.Input'


class Display:
    def __init__(self):
        self.visible = False
        self.bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
        self.owner = Gio.bus_own_name_on_connection(self.bus, DISPLAY_NAME + '.Keyboard', Gio.BusNameOwnerFlags.NONE, None, None)
        self.watch = Gio.bus_watch_name_on_connection(
            self.bus, DISPLAY_NAME, Gio.BusNameWatcherFlags.NONE, self.appeared, self.vanished)

    def appeared(self, *_args):
        self.visible = True

    def vanished(self, *_args):
        self.visible = False

    def send(self, signal, params=None):
        # Address only Shell. Nothing is broadcast or kept for the next frame.
        if self.visible and not self.bus.is_closed():
            try:
                self.bus.emit_signal('org.gnome.Shell', PATH, INTERFACE, signal, params)
            except GLib.Error:
                # The desktop may be closing while the application still has focus.
                pass

    def close(self):
        Gio.bus_unwatch_name(self.watch)
        Gio.bus_unown_name(self.owner)


class GhostKeyboard(IBus.EngineSimple):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self.private = False
        self.focused = False

    def do_focus_in(self):
        self.focused = True
        IBus.EngineSimple.do_focus_in(self)

    def do_focus_out(self):
        self.focused = False
        display.send('Clear')
        IBus.EngineSimple.do_focus_out(self)

    def do_set_content_type(self, purpose, hints):
        self.private = (purpose in (IBus.InputPurpose.PASSWORD, IBus.InputPurpose.PIN)
                        or bool(hints & IBus.InputHints.PRIVATE))
        if self.private:
            display.send('Clear')

    def do_disable(self):
        display.send('Clear')
        IBus.EngineSimple.do_disable(self)

    def do_process_key_event(self, keyval, keycode, state):
        if self.focused and not self.private and display.visible and keycode:
            pressed = not bool(state & IBus.ModifierType.RELEASE_MASK)
            glyph = IBus.keyval_to_unicode(keyval) if pressed else ''
            symbol = ord(glyph) if glyph and glyph.isprintable() and not glyph.isspace() else 0
            display.send('Key', GLib.Variant('(uub)', (keycode, symbol, pressed)))
        return IBus.EngineSimple.do_process_key_event(self, keyval, keycode, state)


if __name__ == '__main__':
    IBus.init()
    bus = IBus.Bus()
    if bus.is_connected():
        display = Display()
        factory = IBus.Factory.new(bus.get_connection())
        for name in ('ghost-desktop-us', 'ghost-desktop-ara'):
            factory.add_engine(name, GhostKeyboard.__gtype__)
        loop = GLib.MainLoop()
        bus.connect('disconnected', lambda *_: loop.quit())
        bus.request_name(ENGINE_NAME, 0)
        try:
            loop.run()
        finally:
            display.close()
