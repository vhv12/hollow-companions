import Cairo from 'cairo';
import St from 'gi://St';

// The elbow is part of one continuous stroke; there is no separate joint sprite.
function paintArm(cr, [sx, sy, ex, ey, px, py]) {
    const ax = ex + (sx - ex) * 0.37, ay = ey + (sy - ey) * 0.37;
    const bx = ex + (px - ex) * 0.33, by = ey + (py - ey) * 0.33;
    cr.moveTo(sx, sy);
    cr.lineTo(ax, ay);
    cr.curveTo(ex, ey, ex, ey, bx, by);
    cr.lineTo(px, py);
    cr.setSourceRGB(0.129, 0.110, 0.149);
    cr.setLineWidth(6.2);
    cr.stroke();
}

export class Arms {
    constructor() {
        this.actor = new St.DrawingArea({x: 0, y: 120, width: 300, height: 100, reactive: false});
        this.points = [];
        this.actor.connect('repaint', area => {
            const cr = area.get_context();
            const [w, h] = area.get_surface_size();
            cr.scale(w / 300, h / 100);
            cr.translate(0, -120);
            cr.setLineCap(Cairo.LineCap.ROUND);
            cr.setLineJoin(Cairo.LineJoin.ROUND);
            for (const arm of this.points)
                paintArm(cr, arm);
            cr.$dispose();
        });
    }

    update(arms) {
        if (this.points.length && arms.every((arm, i) =>
            arm.every((n, j) => Math.abs(n - this.points[i][j]) < 0.09)))
            return;
        this.points = arms;
        this.actor.queue_repaint();
    }
}
