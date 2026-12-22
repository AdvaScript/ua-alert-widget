import Clutter from 'gi://Clutter'
import GLib from 'gi://GLib'
import Soup from 'gi://Soup?version=3.0'
import St from 'gi://St'
import * as Main from 'resource:///org/gnome/shell/ui/main.js'
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js'

export default class UAAlert extends Extension {
    enable() {
        this.widget = makeWidget()
        const group = global.window_group
        const background = Main.layoutManager._backgroundGroup
        if (background && background.get_parent() === group)
            group.insert_child_above(this.widget.actor, background)
        else
            group.insert_child_at_index(this.widget.actor, 0)
        const place = () => {
            const screen = Main.layoutManager.primaryMonitor
            if (screen) this.widget.actor.set_position(screen.x+screen.width-432,screen.y+56)
        }
        this.monitorSignal = Main.layoutManager.connect('monitors-changed',place)
        place()
    }
    disable() {
        Main.layoutManager.disconnect(this.monitorSignal)
        this.widget.stop()
        this.widget.actor.destroy()
        this.widget = null
    }
}
