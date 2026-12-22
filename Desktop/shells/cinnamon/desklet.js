const Desklet = imports.ui.desklet
const {Clutter, GLib, Soup, St} = imports.gi

class AlertDesklet extends Desklet.Desklet {
    constructor(metadata, id) {
        super(metadata,id)
        this.widget = makeWidget()
        this.setContent(this.widget.actor)
        this.setHeader('UA Alert')
    }
    on_desklet_removed() {
        this.widget.stop()
    }
}
function main(metadata,id) {
    return new AlertDesklet(metadata,id)
}
