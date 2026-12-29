// Logger case, sauna or hot tub (role, set in parts.scad). Wall mounted, roof falling away from the wall so
// splashes run off the front. Parts come from parts.scad (carrier, Heltec, breakout, button, LiPo, USB-C, M8 cable, whip).
//
// Case frame: u across the wall, v out from the wall, w up. Seen from the front, u runs right to left.
// Landscape: the carrier lies along the wall in the upper row, so the OLED reads 128 x 64 as the
// firmware draws it. As seen from the front: screen left of centre, breakout on the right above the
// cable entry, Heltec USB-C end on the left. Lower row: LiPo on the left, button on the right,
// panel USB-C between them in the floor.
//
// Hot tub: same style, seal and bracket, smaller. No breakout, so the lid sits just above the OLED and the screen
// is close to the surface. The 40 x 60 carrier is turned 180 degrees, as in the docs/11 diagram: parts strip at the
// bottom over the panel USB-C and M8 entry, Heltec USB-C end on the right, with room for a cable with the lid off.
// On the right, the LiPo stands on end on the back wall, lead down towards the Heltec's battery socket, above the
// button so the button's lugs stay clear of it, and behind the upper right lid pillar, which stops short of the back
// wall to let it in. The lid bolts into M3 heat-set inserts.
//
// Preview:  openscad hardware/enclosures/case.scad
// STL:      openscad -D 'show="body"' -o logger-body.stl hardware/enclosures/case.scad  (and "lid")
//           add -D 'role="hottub"' for the hot tub

include <parts.scad>
parts_layout = false;

show = "all";           // "all", "body", "lid", "bracket", "gasket", "parts", "shell", "inside" (body and parts, no lid),
                        // "mounts" (body with the mounting points highlighted);
                        // "print_body", "print_lid", "print_bracket", "print_gasket", "print_washer" for export;
                        // "print_tpu" lays out both TPU parts; "echo_layout" prints the label anchors
section = false;        // true: cut away the left half to see inside
label = hottub ? "HOT TUB" : "SAUNA";   // engraved on the lid; "" for none

// ---- Shell
wall = 3;
lid_t = 3;
R = 5;                  // outside edge radius; inside radius is R - wall, so the wall stays 3 mm
W_in = hottub ? 101     // hot tub (front view, right to left): LiPo 30 | carrier 60 | margin 11
    : 116;              // inside width (front view, right to left): cable bend space 15 | breakout and carrier 91.2 | margin 9.8
D_in = hottub ? 28.75   // hot tub: lid's inside face, and so the pane, 1 mm above the OLED
    : 34;               // inside depth, back wall to lid (4 mm of it is the wall-mount pocket behind the parts)
Hb_out = hottub ? 70    // hot tub: the LiPo stops under the sloping roof, with 3 mm spare in case it is longer than its label
    : 76;               // outside height at the wall: lower row 27 | carrier 30 | headroom, so the Heltec clears the
                        // sealing rim at the top of the opening when it is plugged in (checked by the assert below)
roof_deg = 15;          // roof slope, falls away from the wall
t = tan(roof_deg);
W_out = W_in + 2 * wall;
D_body = wall + D_in;               // body depth; the lid sits on top of this
D_out = D_body + lid_t;
function roof(v) = Hb_out - t * v;                 // outside roof line (before rounding)
function ceil_w(v) = roof(v) - wall / cos(roof_deg);  // inside ceiling

// ---- Placement of the parts inside (all in outside coordinates)
standoff = 8;                       // carrier underside to the back wall: the mount pocket's 4 mm, then 4 mm for the solder tails
v_car = wall + standoff;
heltec_cx = (hx(sock_col) + hx(sock_col + 17)) / 2;
heltec_cy = (hy(sock_j3) + hy(sock_j2)) / 2;
// Window centre on the carrier. Sauna: the OLED module's centre. Hot tub: its viewing area, from the top photo
oled_cx = hottub ? heltec_cx + oled_view_dx : heltec_cx - heltec_l / 2 + (heltec_l - 48.1) + oled_l / 2;
oled_cy = hottub ? heltec_cy + oled_view_dy : heltec_cy;
car_dir = hottub ? -1 : 1;          // sauna: carrier x runs along +u, y down. Hot tub: turned 180 degrees, x along -u, y up
u_car = hottub ? 93                 // carrier x = 0, on the left seen from the front; its USB-C end 1 mm past the LiPo
    : wall + 15 + 21.2;             // carrier x = 0; breakout terminals (x = -21.2) 15 mm from the right-hand wall
w_car = hottub ? 14                 // carrier y = 0 (row 01 edge) at the bottom, clear of the panel USB-C's tails
    : wall + 57;                    // carrier y = 0 (row 01 edge) at the top; y = 30 sits just above the lower row
lipo_u0 = hottub ? 7                // on end, between the side wall and the carrier
    : wall + 64;                    // LiPo, lead end towards the Heltec battery socket (left, seen from the front)
lipo_w0 = hottub ? 20               // above the button's lugs
    : wall + 1;
lipo_lead = 6;                      // flexible, so drawn short
lipo_v0 = hottub ? wall + 1         // on the back wall: no mount pocket here. 1 mm for foam tape
    : wall + 4.5;                   // LiPo back face, clear of the mount pocket
// ---- Seal, screws, details
oring_w = 2.2;          // groove for 2 mm O-ring cord
oring_d = 1.5;
frame_w = 7;            // rim width at the opening (wall plus an inward frame), carries the groove
frame_d = 3;            // full-width depth of the frame; behind that its underside slopes at 45 degrees so it prints back-down
oring_inset = 4.2;      // groove centre line from the outside; leaves 1.7 mm of frame inside the groove and 2 mm outside
reveal = 0.7;           // shadow line round the lid seam
tap_d = 2.5;            // pilot for M3 self-tapping screws (no heat-set inserts)
tap_depth = 10;         // thread engagement for an M3 x 12 through the 3 mm lid
screw_d = 3.4;
csk_d = 6.8;            // M3 countersunk head
boss_d = 8;
screw_in = hottub ? 6 : 5.5;   // from the inside wall. Hot tub: 0.5 further in, to leave about 1.2 mm between the insert's 5 mm knurl and the seal groove
screw_top = hottub ? 52.6 : 58;
screws = [[wall + screw_in, wall + screw_in], [wall + screw_in, screw_top], [W_out - wall - screw_in, wall + screw_in], [W_out - wall - screw_in, screw_top]];  // [u, w]
insert_d = 4.2;         // hot tub lid: M3 heat-set insert, 5 mm outside x 4 long (supplier drawing). The usual hole for a 5 mm knurl
insert_depth = 5;       // insert length plus 1 for melted plastic; below it a 3.2 mm clearance hole takes a longer bolt
// Carrier posts under the perfboard's four corner mounting holes: 1.8 mm in from the end edges and 2.2 mm from
// the long edges (measured from a photo against the 2.54 mm hole grid). Hot tub: 1.9 and 1.8, from its top photo.
hole_in_x = hottub ? 1.9 : 1.8;
hole_in_y = hottub ? 1.8 : 2.2;
standoff_xy = [for (x = [hole_in_x, carrier_l - hole_in_x], y = [hole_in_y, carrier_w - hole_in_y]) [x, y]];
standoff_d = 5;
m3_pilot = 2.5;         // M3 bolts cut their own thread in the print (breakout posts, lid)
m3_pilot_depth = 7;
m2_pilot = 1.7;         // M2 bolts into the carrier posts: the perfboard's corner holes are M2 (panel USB-C pilots are 1.8, set where they are cut)
m2_pilot_depth = 6;

// Breakout posts under its two mounting holes at the terminal edge (about 2.5 mm in from the edges).
// They also take the force of tightening the terminals.
mx_hole_in = 2.85;      // hole centres in from the terminal edge (set from a caliper check on the first print)
rest_xy = hottub ? [] : [[hx(mx_header_col) + 2 - mx_l + mx_hole_in, (carrier_w - mx_w) / 2 + 2.5], [hx(mx_header_col) + 2 - mx_l + mx_hole_in, (carrier_w + mx_w) / 2 - 2.5]];
rest_d = 6;
breakout_under_z = carrier_t + mx_header_h + pin_spacer;   // breakout underside above the carrier underside

// LiPo pocket: 1 mm clearance for foam, low fences so they stay under the carrier
lipo_gap = 1;
fence_t = 2;            // the end fence overlaps the corner screw pillar, so the two merge cleanly
fence_h = 7.5;          // stays under the carrier

// Cable-tie point on the floor beside the M8 entry
tie_off = 7;            // from the cable centre, along u

// Hot tub: floor parts under the carrier, inside the rim frame's slope (v < 24). The panel USB-C's leads leave the
// carrier's left end, so the socket sits on the left.
usb_u = hottub ? 78 : wall + 52; usb_v = hottub ? 21 : 22;
m8_u = hottub ? u_car - hx(15) : wall + 12.5;   // sauna: under the bend space. Hot tub: straight below the M8 socket's centre pin (O03)
m8_v = hottub ? 18 : v_car + 17.9;  // sauna: level with the terminal blocks
vent_u = hottub ? 39 : wall + 86; vent_v = hottub ? 18 : 28;
ant_boss_d = 15;
ant_u = W_out / 2; ant_v = ant_boss_d / 2;   // centred on the roof, its flat back flush with the back face
ant_boss_top = Hb_out + 1;
ant_panel = whip_thread_free - whip_nut_t - 0.9;   // plastic the bulkhead thread passes through: 3.5 mm (0.9 left for the TPU washer)
ant_cbore_d = 12;                   // counterbore from inside for the connector body
ant_inside = ant_panel + 3;         // model only: SMA stack below the boss top

// The Heltec must pass the sealing rim at the top of the opening when it is plugged in.
assert(roof(D_body) - frame_w > w_car - car_dir * heltec_cy + heltec_w / 2 + 1, "Heltec does not clear the rim: raise Hb_out");
// ---- Wall mount: a dovetail bracket screwed to the wall; the case slides down onto it and sits flush.
// The pocket in the case back is open at the bottom and closed at the top, which carries the weight.
// Its sides are undercut at 45 degrees, so the case can't pull off the wall or slide sideways.
// Gravity holds it down; lift it straight up to remove.
mount_u = W_out / 2;
mount_mouth = 16;                   // pocket width at the back face; the pocket roof is a 25 mm bridge when printed
mount_d = 4.3;                      // pocket depth; floor width = mouth + 2 x depth
mount_top = 50;                     // closed top of the pocket
mount_clear = 0.2;                  // per side, bracket to pocket
bracket_t = 4;
bracket_w0 = 6;                     // bracket bottom when seated (top is at mount_top)
mount_floor = 2.7;                  // material behind the pocket floor, inside the case
bracket_screw_w = [14, 30];

// OLED window, from the OLED position in the parts frame
oled_top_v = v_car + carrier_t + socket_h + pin_spacer + heltec_pcb_t + oled_h;
win_u = u_car + car_dir * oled_cx;
win_w = w_car - car_dir * oled_cy;
win_l = 25;             // see-through opening, across. EST: 0.96" active area is about 22 x 11
win_h = 14;
win_chamfer = 1.2;
pc_l = 31; pc_h = 19.6; pc_t = 1;   // polycarbonate pane, bonded inside

btn_u = wall + (hottub ? 22 : 28); btn_w = wall + (hottub ? 15 : 14);   // lower row, under the breakout (its nut must stay below the breakout board). Hot tub: below the LiPo
label_u = win_u; label_w = btn_w;   // label under the screen, level with the button

// ---- Shapes

// Rounded trapezoid prism: hull of spheres whose surfaces touch every face of the sharp shape.
// With radius r < R it is the same shape shrunk by R - r, which gives an even wall.
// Where an edge meets the back or front face, the rounding finishes in a 45 degree lip, so neither face's
// edge overhangs when that face is printed on the bed (body on its back, lid on its front).
module rounded(r) {
    k = R / cos(roof_deg);
    lip = r * (sqrt(2) - 1);   // the 45 degree cone meets the sphere tangentially
    hull() for (u = [R, W_out - R], p = [[R, R], [D_out - R, R], [D_out - R, roof(D_out - R) - k], [R, roof(R) - k]]) {
        translate([u, p[0], p[1]]) sphere(r = r, $fn = 36);
        dv = p[0] < D_out / 2 ? -r : r;
        translate([u, p[0] + dv - (dv > 0 ? 0.01 : 0), p[1]]) rotate([-90, 0, 0]) cylinder(r = lip, h = 0.01, $fn = 36);
    }
}
// 2D teardrop for holes that print horizontally: the point (towards +y) keeps the roof at 45 degrees.
// cap > 0 flattens the point at y = cap (a short bridge) where the full point would break out.
module teardrop(d, cap = 0) {
    intersection() {
        hull() { circle(d = d, $fn = 48); translate([0, d / 2 * sqrt(2)]) square(0.01, center = true); }
        if (cap > 0) translate([-d, -d]) square([2 * d, d + cap]); else translate([-d, -d]) square([2 * d, 3 * d]);
    }
}
module vslab(v0, v1) { translate([-50, v0, -50]) cube([W_out + 100, v1 - v0, Hb_out + 100]); }
module along_v(u, v, w, h, d, fn = 32) { translate([u, v, w]) rotate([-90, 0, 0]) cylinder(d = d, h = h, $fn = fn); }

// Map a parts.scad frame into the case frame: x along u (leftwards seen from the front), y down,
// z out from the wall. A rotation, not a mirror.
module in_case(u0, v0, w0) {
    multmatrix([[1, 0, 0, u0], [0, 0, 1, v0], [0, -1, 0, w0], [0, 0, 0, 1]]) children();
}
// The carrier's frame: as in_case for the sauna, turned 180 degrees for the hot tub (x rightwards seen from the front, y up).
module on_carrier() {
    multmatrix([[car_dir, 0, 0, u_car], [0, 0, 1, v_car], [0, -car_dir, 0, w_car], [0, 0, 0, 1]]) children();
}

// Front outline of the body at the seam, as a 2D rounded rectangle in (u, w), shrunk by `inset`.
module front2d(inset) {
    h = roof(D_body);
    offset(r = R - inset) offset(delta = -R) square([W_out, h]);
}
module ring_v(inset0, inset1, v0, v1) {
    translate([0, v1, 0]) rotate([90, 0, 0]) linear_extrude(height = v1 - v0)
        difference() { front2d(inset0); front2d(inset1); }
}
module rrect_v(cu, cw, l_u, l_w, r, v0, v1) {
    // rounded rectangle centred on (cu, cw), extruded along v
    translate([0, v1, 0]) rotate([90, 0, 0]) linear_extrude(height = v1 - v0)
        translate([cu, cw]) offset(r = r) square([l_u - 2 * r, l_w - 2 * r], center = true);
}

// Dovetail cross-section in (u, v): `mouth` wide at the wall, widening at 45 degrees to depth d.
module dovetail(mouth, d, w0, w1, below = 0) {
    translate([0, 0, w0]) linear_extrude(height = w1 - w0) polygon([
        [mount_u - mouth / 2, -below], [mount_u + mouth / 2, -below], [mount_u + mouth / 2, 0],
        [mount_u + mouth / 2 + d, d], [mount_u - mouth / 2 - d, d], [mount_u - mouth / 2, 0]]);
}
module mount_pocket() { dovetail(mount_mouth, mount_d, -1, mount_top, below = 1); }
module mount_backing() {
    // material inside the case behind the pocket floor
    translate([mount_u - mount_mouth / 2 - mount_d - 2.5, wall - 0.5, 0])
        cube([mount_mouth + 2 * mount_d + 5, mount_d + mount_floor - wall + 0.5, mount_top + 2.5]);
}
// Wall bracket, in its seated position: back face on the wall (v = 0), hidden inside the pocket.
module bracket() {
    m = mount_mouth - 2 * mount_clear;
    difference() {
        dovetail(m, bracket_t, bracket_w0, mount_top - mount_clear);
        for (w = bracket_screw_w) {
            translate([mount_u, -1, w]) rotate([-90, 0, 0]) cylinder(d = 4.5, h = bracket_t + 2, $fn = 24);
            translate([mount_u, bracket_t + 0.01, w]) rotate([90, 0, 0]) cylinder(d1 = 8.5, d2 = 4.5, h = 2, $fn = 32);
        }
    }
}

module boss(p) {
    // screw pillar merged into the nearest side wall, with a 45 degree underside so it prints upright
    side = p[0] < W_out / 2 ? 0 : W_out - wall - 1;
    reach = p[0] < W_out / 2 ? p[0] - wall : W_out - wall - p[0];
    hull() {
        along_v(p[0], wall - 0.5, p[1], D_body - wall + 0.5, boss_d);
        translate([side, wall - 0.5, p[1] - boss_d / 2 - reach]) cube([wall + 1, D_body - wall + 0.5, boss_d + reach]);
    }
}
// Hot tub, upper right: stops short of the back wall so the LiPo fits behind it, on a 45 degree gusset from the side wall.
module boss_short(p) {
    v0 = D_body - tap_depth - 1;
    reach = p[0] - wall + boss_d / 2;
    hull() {
        along_v(p[0], v0, p[1], D_body - v0, boss_d);
        translate([wall - 1, v0 - reach, p[1] - boss_d / 2]) cube([1, D_body - v0 + reach, boss_d]);
    }
}
module ant_boss() {
    h0 = ceil_w(ant_v) - 3;
    translate([ant_u, ant_v, h0]) hull() {
        cylinder(d = ant_boss_d, h = ant_boss_top - h0 - 1.5, $fn = 48);
        translate([0, 0, ant_boss_top - h0 - 1.5]) rotate_extrude($fn = 48) translate([ant_boss_d / 2 - 1.5, 0]) circle(r = 1.5, $fn = 16);
        translate([-ant_boss_d / 2, -ant_v, 0]) cube([ant_boss_d, ant_v, ant_boss_top - h0 - 1.5]);   // flat back
    }
}
module standoffs() {
    for (c = standoff_xy) on_carrier()
        translate([c[0], c[1], -standoff - 0.5]) cylinder(d = standoff_d, h = standoff + 0.5, $fn = 32);
}
module rest_posts() {
    for (c = rest_xy) on_carrier()
        translate([c[0], c[1], -standoff - 0.5]) cylinder(d = rest_d, h = standoff + 0.5 + breakout_under_z, $fn = 32);
}
module lipo_fences() {
    if (hottub) {
        // on end and off the floor: fenced on the sides, the right-hand fence joined to the side wall. It rests on two
        // stubs, with the lead between them, and the roof stops it at the top.
        u1 = lipo_u0 + lipo_w + lipo_gap;
        top = lipo_w0 + lipo_l + lipo_gap;
        bottom = lipo_w0 - lipo_gap - fence_t;
        translate([wall - 0.5, wall - 0.5, bottom]) cube([lipo_u0 - lipo_gap - wall + 0.5, fence_h + 0.5, top - bottom]);
        translate([u1, wall - 0.5, bottom]) cube([fence_t, fence_h + 0.5, top - bottom]);
        translate([lipo_u0 - lipo_gap, wall - 0.5, bottom]) cube([7, fence_h + 0.5, fence_t]);
        translate([u1 + fence_t - 8, wall - 0.5, bottom]) cube([8, fence_h + 0.5, fence_t]);
    } else {
        u0 = lipo_u0 - lipo_gap - fence_t;
        u1 = lipo_u0 + lipo_l + lipo_gap;
        top = lipo_w0 + lipo_w + lipo_gap;
        for (u = [u0, u1]) translate([u, wall - 0.5, wall - 0.5]) cube([fence_t, fence_h + 0.5, top - wall + 0.5 + fence_t]);
        translate([u0, wall - 0.5, top]) cube([u1 + fence_t - u0, fence_h + 0.5, fence_t]);
    }
}
module tie_point() {
    // a bridge on the floor; the tie threads through it and round the cable
    translate([m8_u + tie_off, m8_v, wall - 0.5]) difference() {
        hull() {
            translate([-4, -3, 0]) cube([8, 6, 5.5]);
            translate([-4, -3 - 5.5, 0]) cube([8, 0.01, 0.5]);   // 45 degree ramp underneath, for printing back-down
        }
        translate([-2.25, -10, 1.5]) cube([4.5, 14, 2.2]);
    }
}
// Inward frame round the opening: full width for frame_d, then a 45 degree underside back to the wall.
// The opening is a union, not one hull: a hull would join the slope's start to the top edge and thin the
// full-width band away (the first print frayed there).
module frame() {
    v_full = D_body - frame_d;
    v_start = v_full - (frame_w - 0.5);   // starts inside the wall everywhere, even under the sloping ceiling
    difference() {
        translate([0, D_body, 0]) rotate([90, 0, 0]) linear_extrude(height = D_body - v_start) front2d(1);
        translate([0, D_body + 1, 0]) rotate([90, 0, 0]) linear_extrude(height = frame_d + 1.01) front2d(frame_w);
        hull() {
            translate([0, v_full + 0.01, 0]) rotate([90, 0, 0]) linear_extrude(height = 0.02) front2d(frame_w);
            translate([0, v_start + 0.01, 0]) rotate([90, 0, 0]) linear_extrude(height = 0.02) front2d(0.5);
        }
    }
}

module mounts_raw() {
    for (p = screws) if (hottub && p == screws[1]) boss_short(p); else boss(p);
    standoffs();
    rest_posts();
    lipo_fences();
    tie_point();
    mount_backing();
}
module mount_holes() {
    // M3 pilots in the lid bosses (hot tub: heat-set inserts), the carrier posts and the breakout posts
    for (p = screws) {
        along_v(p[0], D_body - tap_depth, p[1], tap_depth + 1, hottub ? 3.2 : tap_d, 24);
        if (hottub) along_v(p[0], D_body - insert_depth, p[1], insert_depth + 1, insert_d, 32);
    }
    for (c = standoff_xy) on_carrier() translate([c[0], c[1], -m2_pilot_depth]) cylinder(d = m2_pilot, h = m2_pilot_depth + 1, $fn = 24);
    for (c = rest_xy) on_carrier() translate([c[0], c[1], breakout_under_z - m3_pilot_depth]) cylinder(d = m3_pilot, h = m3_pilot_depth + 1, $fn = 24);
}
module solids_inside() {
    // clipped to the outer shape so nothing pokes through the rounded edges
    intersection() {
        rounded(R);
        union() {
            mounts_raw();
            frame();
        }
    }
    ant_boss();   // stands proud of the roof on purpose
}

module body() {
    difference() {
        union() {
            intersection() { rounded(R); vslab(-1, D_body); }
            solids_inside();
        }
        difference() { hull() { rounded(R - wall); translate([0, 1, 0]) rounded(R - wall); } solids_inside(); }
        // shadow line at the seam
        intersection() { vslab(D_body - reveal, D_body + 1); difference() { vslab(-1, D_out + 1); rounded(R - reveal); } }
        // O-ring groove in the rim
        ring_v(oring_inset - oring_w / 2, oring_inset + oring_w / 2, D_body - oring_d, D_body + 1);
        mount_holes();
        // wall-mount pocket
        mount_pocket();
        // bottom face: M8 cable, USB-C (recessed flange, shell, M2 pilots), breather vent
        translate([m8_u, m8_v, -1]) cylinder(d = m8_cable_d + 0.6, h = wall + 2, $fn = 32);   // round, so it seals round the cable
        translate([usb_u - (pusb_flange_l + 0.4) / 2, usb_v - (pusb_flange_w + 0.4) / 2, -1]) cube([pusb_flange_l + 0.4, pusb_flange_w + 0.4, pusb_flange_t + 1]);
        translate([usb_u - (pusb_shell_l + 0.4) / 2, usb_v - (pusb_shell_w + 0.4) / 2, -1]) cube([pusb_shell_l + 0.4, pusb_shell_w + 0.4, wall + 2]);
        for (sx = [-1, 1]) translate([usb_u + sx * pusb_hole_pitch / 2, usb_v, pusb_flange_t - 0.5]) cylinder(d = 1.8, h = wall, $fn = 16);
        translate([vent_u, vent_v, -1]) linear_extrude(height = wall + 2) teardrop(6);
        // antenna bulkhead hole
        translate([ant_u, ant_v, ceil_w(ant_v) - 10]) cylinder(d = whip_hole_d + 0.3, h = 30, $fn = 48);   // round: no gap round the thread
        // counterbore from inside, so the thread only passes through ant_panel of plastic
        translate([ant_u, ant_v, ceil_w(ant_v) - 10]) cylinder(d = ant_cbore_d, h = ant_boss_top - ant_panel - (ceil_w(ant_v) - 10), $fn = 48);
    }
}

module lid() {
    difference() {
        union() {
            intersection() { rounded(R); vslab(D_body, D_out); }
            // window pad, down to 1 mm above the OLED. Hot tub: the lid is already there
            if (!hottub) rrect_v(win_u, win_w, 36, 26, 3, oled_top_v + 1, D_body + 0.01);
        }
        // shadow line at the seam
        intersection() { vslab(D_body - 1, D_body + reveal); difference() { vslab(-1, D_out + 1); rounded(R - reveal); } }
        // countersunk M3 screws
        for (p = screws) {
            along_v(p[0], D_body - 1, p[1], lid_t + 2, screw_d, 24);
            translate([p[0], D_out + 0.01, p[1]]) rotate([90, 0, 0]) cylinder(d1 = csk_d, d2 = screw_d, h = (csk_d - screw_d) / 2, $fn = 32);
        }
        // OLED opening with a chamfered bezel, and the pocket for the pane behind it
        rrect_v(win_u, win_w, win_l, win_h, 1.5, oled_top_v - 1, D_out + 1);
        hull() {
            rrect_v(win_u, win_w, win_l, win_h, 1.5, D_out - win_chamfer, D_out - win_chamfer + 0.01);
            rrect_v(win_u, win_w, win_l + 2 * win_chamfer, win_h + 2 * win_chamfer, 1.5 + win_chamfer, D_out, D_out + 0.5);
        }
        rrect_v(win_u, win_w, pc_l, pc_h, 1, oled_top_v + 1 - 0.01, oled_top_v + 1 + pc_t);
        // button hole, with a fine engraved ring around it
        along_v(btn_u, D_body - 1, btn_w, lid_t + 2, btn_thread_d + 0.4, 48);
        translate([btn_u, D_out - 0.4, btn_w]) rotate([-90, 0, 0]) difference() {
            cylinder(d = 25.6, h = 1, $fn = 96);
            translate([0, 0, -1]) cylinder(d = 24.8, h = 3, $fn = 96);
        }
        // engraved label
        if (label != "") translate([label_u, D_out - 0.6, label_w]) multmatrix([[-1, 0, 0, 0], [0, 0, 1, 0], [0, 1, 0, 0], [0, 0, 0, 1]])
            linear_extrude(height = 1) text(label, size = 4.5, font = "Liberation Sans:style=Bold", halign = "center", valign = "center", spacing = 1.35);
    }
}

// ---- Parts in place
module place_carrier() { on_carrier() carrier_assembly(); }
module place_lipo() {
    if (hottub) multmatrix([[0, -1, 0, lipo_u0 + lipo_w], [0, 0, 1, lipo_v0], [-1, 0, 0, lipo_w0 + lipo_l], [0, 0, 0, 1]]) lipo();   // on end, lead end down
    else in_case(lipo_u0, lipo_v0, lipo_w0 + lipo_w) lipo();
}
module place_button() { translate([btn_u, D_out, btn_w]) rotate([-90, 0, 0]) button(lid_t); }
module place_usb() { translate([usb_u, usb_v, 0]) rotate([180, 0, 0]) panel_usbc(); }
module all_parts() {
    place_carrier();
    place_lipo();
    place_button();
    place_usb();
    translate([m8_u, m8_v, -30]) m8_cable(hottub ? 42 : 50);
    translate([ant_u, ant_v, ant_boss_top - ant_inside + whip_sma_l]) whip();
}

// ---- TPU parts (TPU 95A)
// Lid gasket, sitting in the body's groove. A base fills the bottom of the groove; a thin lip rises at
// 55 degrees towards the outside and stands gasket_proud above the rim. Closing the lid bends the lip down
// instead of squashing solid TPU: 95A is too hard for four corner screws to compress as a solid bead.
// The lid seats on the rim, so the squeeze is always gasket_proud, however tight the screws.
gasket_base_w = 1.9;    // in the 2.2 mm groove: 0.15 mm each side, so it stays put with the lid off
gasket_base_h = 0.8;
gasket_proud = 0.4;     // above the rim
gasket_lip_w = 0.9;     // width of the lip in each layer: two TPU lines
gasket_lip_angle = 55;  // from horizontal: a 35 degree overhang, so no supports
gasket_step = 0.05;     // the lip is built from thin slices; the slicer re-slices it anyway
module gasket() {
    // Built lying flat: 2D outline in (u, w), height from the groove floor towards the lid.
    // Profile x is measured outwards from the groove centre line, so inset = oring_inset - x.
    c = oring_inset;
    top = oring_d + gasket_proud;
    x0 = -gasket_base_w / 2;
    module band(x_in, x_out) { difference() { front2d(c - x_out); front2d(c - x_in); } }
    linear_extrude(height = gasket_base_h) band(-gasket_base_w / 2, gasket_base_w / 2);
    for (z = [gasket_base_h : gasket_step : top - gasket_step / 2]) {
        xi = x0 + (z - gasket_base_h) / tan(gasket_lip_angle);
        translate([0, 0, z - 0.001]) linear_extrude(height = gasket_step + 0.002) band(xi, xi + gasket_lip_w);
    }
}
module place_gasket() {
    // groove floor at v = D_body - oring_d; the print frame's (x, y, z) is the case's (u, w, v)
    multmatrix([[1, 0, 0, 0], [0, 0, 1, D_body - oring_d], [0, 1, 0, 0], [0, 0, 0, 1]]) gasket();
}

// Antenna washer: under the bulkhead nut on the roof, sealing the thread. Takes the 0.9 mm left on the thread.
ant_washer_id = 6.3;    // snug on the 1/4-36 SMA thread
ant_washer_od = 10;     // covers the 8 mm nut
ant_washer_t = 0.8;
module ant_washer() {
    linear_extrude(height = ant_washer_t) difference() { circle(d = ant_washer_od, $fn = 64); circle(d = ant_washer_id, $fn = 64); }
}

// Print orientation: body on its back; lid on its outer face; bracket on its wide (front) face.
module print_part() {
    if (show == "print_body") rotate([90, 0, 0]) body();
    if (show == "print_lid") translate([0, 0, D_out]) rotate([-90, 0, 0]) lid();
    if (show == "print_bracket") translate([0, 0, bracket_t]) rotate([-90, 0, 0]) bracket();
    if (show == "print_gasket" || show == "print_tpu") gasket();
    if (show == "print_washer") ant_washer();
    if (show == "print_tpu") translate([W_out / 2, roof(D_body) / 2, 0]) ant_washer();
}

// Label anchors for the layout image, [text, [[u, w], ...]], read by make_views.py.
layout_parts = hottub ? [
    ["Heltec + OLED, on the carrier's sockets", [[win_u, win_w]]],
    ["Heltec USB-C: room for a cable with the lid off", [[u_car - carrier_l + 2.5, win_w]]],
    ["Button socket, B and C on row 03", [[u_car - hx(3), w_car + hy(3)]]],
    ["M8 socket, N to P on row 03", [[u_car - hx(15), w_car + hy(3)]]],
    ["LiPo 1100 mAh, on end on the back wall, lead down", [[lipo_u0 + lipo_w / 2, lipo_w0 + 25]]],
    ["Button, fixed to the lid", [[btn_u, btn_w]]],
    ["Panel USB-C, screwed to the floor", [[usb_u, wall + 5]]],
    ["M8 cable in, tied to the floor", [[m8_u, wall + 10]]],
    ["Antenna bulkhead", [[ant_u, ant_boss_top - 1]]],
] : [
    ["Heltec + OLED, on the carrier's sockets", [[win_u, win_w]]],
    ["Carrier perfboard", [[u_car + 12, w_car - 26]]],
    ["MAX31865 breakout", [[u_car - 4, w_car - 6]]],
    ["Screw terminals: PT100 cores", [[u_car - 17.7, w_car - 15]]],
    ["LiPo 1100 mAh", [[lipo_u0 + 20, wall + 13.5]]],
    ["Button, fixed to the lid", [[btn_u, btn_w]]],
    ["Panel USB-C, screwed to the floor", [[usb_u, wall + 5]]],
    ["M8 cable in, tied to the floor", [[m8_u, wall + 10]]],
    ["Antenna bulkhead", [[ant_u, ant_boss_top - 1]]],
];
layout_mounts = [
    ["Carrier posts at its corner holes: M2, 1.7 mm pilot", [for (c = [standoff_xy[2], standoff_xy[3]]) [u_car + car_dir * c[0], w_car - car_dir * c[1]]]],
    ["Carrier posts at its corner holes: M2, 1.7 mm pilot", [for (c = [standoff_xy[0], standoff_xy[1]]) [u_car + car_dir * c[0], w_car - car_dir * c[1]]]],
    if (!hottub) ["Breakout posts at its mounting holes: M3, 2.5 mm pilot", [for (c = rest_xy) [u_car + c[0], w_car - c[1]]]],
    hottub ? ["LiPo pocket: foam tape or hot glue", [[lipo_u0 + 3, lipo_w0 - lipo_gap - fence_t / 2], [lipo_u0 + lipo_w - 3, lipo_w0 - lipo_gap - fence_t / 2]]]
           : ["LiPo pocket: foam tape or hot glue", [[lipo_u0 + 20, wall + 1 + lipo_w + lipo_gap + fence_t / 2]]],
    ["Cable-tie point", [[m8_u + tie_off, wall + 3]]],
    ["Behind: wall-mount pocket", [[mount_u, mount_top - 4]]],
    ["USB-C: 2 x M2 into the floor", [[usb_u - pusb_hole_pitch / 2, wall], [usb_u + pusb_hole_pitch / 2, wall]]],
    ["Antenna bulkhead hole", [[ant_u, ceil_w(ant_v) - 2]]],
    for (p = screws) [hottub ? "Lid: M3 heat-set insert" : "Lid: M3, 2.5 mm pilot", [[p[0], p[1]]]],
];
if (show == "echo_layout") { echo(layout_parts = layout_parts); echo(layout_mounts = layout_mounts); echo(extent = [W_out, ant_boss_top]); }

module scene() {
    print_part();
    if (show == "mounts") {
        color("#e8e4dc") body();
        // drawn a hair proud so the highlight wins over the identical body faces in a front view
        color("#d35400") translate([0, 0.05, 0]) difference() { intersection() { rounded(R); mounts_raw(); } mount_holes(); }
    }
    if (show == "inside") {
        color("#e8e4dc") body();
        place_carrier(); place_lipo(); place_button(); place_usb();
        translate([m8_u, m8_v, 0]) m8_cable(hottub ? 12 : 25);
    }
    if (show == "all" || show == "body" || show == "shell") color("#e8e4dc") body();
    if (show == "all" || show == "lid" || show == "shell") color("#f2efe9") lid();
    if (show == "all" || show == "gasket") color("#2b2b2b") place_gasket();
    if ((show == "all" && !section) || show == "bracket") color("#9a9a9a") bracket();
    if (show == "all" || show == "parts") all_parts();
}

case_render = true;     // clash checks and other includers set this false
if (case_render) {
    if (section) difference() { scene(); translate([-5, -10, -50]) cube([W_out / 2 + 5, D_out + 20, Hb_out + 150]); } else scene();
}
