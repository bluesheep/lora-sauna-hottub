// Portable display case: a desk wedge. Flat base, upright back, flat top, and a front that leans back
// `tilt` degrees so the screen faces up towards you on a table or shelf. Indoors, so no seal.
// No carrier board: the bare Heltec (no pin headers) is clamped into the lid. Part sizes come from parts.scad.
//
// Case frame: x left to right seen from the front, y from the front edge of the base towards the back,
// z up from the table. The lid is the sloping front; its outer face passes through y = 0, z = 0 before rounding.
// Slope frame, for everything that lines up with the screen: x as above, s up the slope from that line,
// n out of the front face (n = 0 on the face, negative inside).
//
// Inside, seen from the front: the Heltec lies parallel to the lid, USB-C at the right, J3 edge at the bottom, OLED
// just behind the window. The lid holds it by the strips along its long edges where the pin pads are, the only
// places on a Heltec with nothing else on them, top or bottom: two rails bear on them from the front, a fixed ledge
// wedges the lower (J3) edge from behind, a separate clamp bar with one M3 bolt wedges the upper (J2) edge, and four
// end stops sit beside its ends. Its USB-C lines up with a slot in the
// right-hand wall (charging and flashing, case shut). The LiPo lies flat on the floor behind it. Button and whip
// go through the top, behind the Heltec's top edge: whip on the left, button on the right.
//
// unit = "hub" makes the hub's case: the same front and Heltec mounting, no LiPo and no 16 mm button, so the body is
// shallower. A push-pin through the lid presses the Heltec's own PRG button, which wakes the hub's screen. The clamp
// and the USB-C cover are the display's.
//
// Preview:  openscad hardware/enclosures/display-case.scad  (add -D 'unit="hub"' for the hub)
// STL:      openscad -D 'show="print_body"' -o display-body.stl hardware/enclosures/display-case.scad  ("print_lid", "print_clamp", "print_cap")
//           openscad -D 'unit="hub"' -D 'show="print_body"' -o hub-body.stl hardware/enclosures/display-case.scad  ("print_lid", "print_prg")

unit = "display";       // "display" or "hub"
hub = unit == "hub";
include <parts.scad>
parts_layout = false;
oled_h = 5.5;           // parts.scad's values for the hot tub's Heltec, from its photos (2026-11-04)
oled_far = 49.7;
lipo_lead = 6;          // flexible, so drawn short

show = "all";           // "all", "body", "lid", "shell" (body and lid), "parts", "inside" (body and parts, no lid),
                        // "mounts" (body with its mounting points highlighted), "lid_inside" (the lid from inside, its
                        // clips highlighted); "print_body", "print_lid", "print_clamp", "print_cap", "print_prg" (hub) for export; "echo_layout" prints the label
                        // anchors; "clash_*" (see the end of the file) for the clash checks
section = false;        // true: cut away the left half to see inside
label = "";             // engraved under the window; "" for none

// ---- Shell
tilt = 20;              // front leans back from upright
sa = sin(tilt); ca = cos(tilt);
wall = 2.5;             // indoor, PETG or PLA
lid_t = 3;              // the lid takes M3 countersunk heads
R = 5;                  // outside edge radius; inside radius is R - wall, so the wall stays even

// ---- Bare Heltec, held by the lid
fit = 0.2;              // board edge to the lid's locating faces
stop_t = 1.2;           // end stops, beside each end of the board
side_gap = 0.3;         // end stops to the side walls
pad_strip = 1.85;       // the lid touches the board only this far in from a long edge: the pin pads (rows 1.32 from
                        // the edge, pads about 1.7 across), so it can press there top and bottom
oled_gap = 1;           // lid's inside face to the OLED top, as on the hot tub
top_parts = 3.3;        // EST: parts on the OLED side at the USB-C end (buttons, LED, chips), up to the receptacle's height
under_room = 5;         // kept clear under the board: the battery socket (about 3.1, the datasheet height less the OLED
                        // side), the LiPo plug and the soldered button wires
n_oled = -(lid_t + oled_gap);       // OLED top
n_top = n_oled - oled_h;            // board's top face
n_bot = n_top - heltec_pcb_t;       // board's underside
n_under = n_bot - under_room;
bx0 = wall + side_gap + stop_t + fit;   // board's far (U.FL) end, on the left
bx1 = bx0 + heltec_l;                   // its USB-C end
W_out = bx1 + fit + stop_t + side_gap + wall;
pin_u = (heltec_l - 17 * pitch) / 2;    // pin 18 from the far end; pin 1 is the same distance from the USB-C end

// ---- Lid fixings: M3 countersunk bolts into heat-set inserts (5 mm outside x 4 long) in four short corner bosses.
// The board fills the width, so two go below it and two above.
reveal = 0.7;
screw_d = 3.4; csk_d = 6.8;
boss_d = 8;
insert_d = 4.2; insert_depth = 5;
bolt_depth = 10;        // M3 x 10 through the 3 mm lid
screw_in = 6;           // boss centre from the inside wall
boss_l = 10;            // along -n from the seam: takes the insert and the bolt's tip
s_b0 = 9;               // lower pair
bs0 = s_b0 + boss_d / 2 + 0.5;      // board's lower (J3) edge
bs1 = bs0 + heltec_w;               // upper (J2) edge
H_out = ceil(((bs1 + 0.5 + boss_d / 2 + screw_in) * ca - lid_t * sa + wall) * 2) / 2;   // upper pair just above the board
s_open1 = (H_out - wall + lid_t * sa) / ca;   // top of the opening, at the seam
s_b1 = s_open1 - screw_in;
assert(s_b1 - boss_d / 2 >= bs1 + 0.5, "upper lid bosses meet the board");
screws = [[wall + screw_in, s_b0], [W_out - wall - screw_in, s_b0], [wall + screw_in, s_b1], [W_out - wall - screw_in, s_b1]];   // [x, s]

// ---- Slope frame
M_slope = [[1, 0, 0, 0], [0, sa, -ca, 0], [0, ca, sa, 0], [0, 0, 0, 1]];   // (x, s, n) -> (x, y, z)
module on_slope(x, s, n) { multmatrix(M_slope) translate([x, s, n]) children(); }
module on_board() { on_slope(bx0, bs0, n_bot) children(); }   // board frame: x from the far end, y from the J3 edge, z up from the underside
function yz(s, n) = [s * sa - n * ca, s * ca + n * sa];
function sn(y, z) = [y * sa + z * ca, -y * ca + z * sa];
function front_y(z, inset) = (inset + z * sa) / ca;   // y of the plane `inset` behind the front face, at height z
module front_slab(n0, n1) { on_slope(-50, -100, n0) cube([W_out + 100, 300, n1 - n0]); }

// ---- Window, centred on the OLED's viewing area (hot tub top photo)
win_x = bx0 + heltec_l / 2 + oled_view_dx;
win_s = bs0 + heltec_w / 2 + oled_view_dy;
win_l = 25; win_h = 14; win_chamfer = 1.2;
pc_l = 31; pc_h = 17.6; pc_t = 1;   // 1 mm acrylic or polycarbonate pane, bonded into a pocket behind the window;
                                    // 1.8 mm past the window top and bottom, so the lower rail fits beside it

// ---- Lid clips
// Each rail runs the board's length and turns down into an end stop at each corner, so the rail braces the stop
// against a USB-C plug pushing the board end-on (up to 20 N in the USB-C spec). The middle of each end stays open
// for the U.FL pigtail and the USB-C.
rail_in = 0.6;          // rails: rail_in to pad_strip in from each long edge
rail_w = pad_strip - rail_in;
rail_lift = 1;          // where a rail doesn't press on the pads it runs this far above the board
rail_j3 = [6, 44];      // the J3 rail presses here, along the board from its far end: it steps up over J3-18 (GPIO 7) and
                        // J3-1 (GND), where the button wires are soldered
rail_j2 = [2.5, 47.7];  // the J2 rail presses the length of the pin row
stop_s = 4;             // end stops cover this much of each end, at the corners
// The ledge and the clamp both meet the board's back corners on a 45 degree face, so tightening the clamp pushes the
// board down into the ledge and forward onto the rails: no play left, whatever the board's exact width and thickness.
grip_in = 1.2;          // the 45 degree faces reach this far under the board (inside the pad strip) ...
grip_out = 0.8;         // ... and start this far outside its edge: the slack they take up
ledge_u = [9.5, 40.5];  // along the J3 edge: between the lower bosses, clear of the J3-18 and J3-1 joints
ledge_t = 2.4;          // the wall that carries the ledge; solid with the rail
clamp_x = 28.5;         // the bolt's x: between the SMA bulkhead's body and the button
clamp_l = 31;           // along the J2 edge, centred on the bolt: between the upper bosses
clamp_t = 2.6;          // from the board's underside plane to the bar's back
clamp_post_d = 7;
clamp_tongue_d = 8.6;   // the bar where the bolt goes through: wider than the countersink
clamp_post_y = heltec_w + grip_out + 0.9 + clamp_post_d / 2;   // post centre, board frame
clamp_heel = 0.6;       // the bar touches the post only along its outer edge, so the bolt pulls down on the board
assert(win_s - pc_h / 2 >= bs0 + pad_strip + 0.15, "pane pocket meets the lower rail");

// ---- Heltec USB-C slot, right-hand wall: takes the largest plug overmould in the USB-C spec. Open to the seam, so
// the lid closes its top.
usb_s = bs0 + heltec_w / 2;
usb_n = n_top + usbc_h / 2;
usb_slot_l = usbc_plug_w + 1.25;   // along the slope
usb_slot_h = usbc_plug_h + 1.1;    // out of the face
usb_slot_r = 1.5;
usb_face_x = bx1 + 0.5;            // receptacle face, 0.5 past the board's end

// USB-C cover, TPU: a flap that plugs the slot, hinged on an anchor that slides into the slot's open top, above the
// largest plug, before the lid goes on. The lid then traps it.
cap_t = 1.2;            // flap, outside the wall
cap_hinge_t = 0.8; cap_hinge_l = 2.2;   // the fold: long, so it bends gently (the first one, 0.6 x 1, tore) ...
cap_hinge_r = 0.4;      // ... and ramped into the thicker parts at both ends, inside that length
cap_lap = 1.4;          // the flap covers this much round the slot
cap_anchor = [-lid_t - 0.05, -lid_t - 1.35];   // n, top and bottom
cap_bead = 0.6;         // the plug's beads snap behind the wall this far past the slot's sides: more holds tighter
cap_pull = 0.25;        // the beads' slope starts this far inside the wall, so shut they pull the flap against it
cap_side = 2.4;         // the plug's short sides, which carry the beads: thick, so they don't just bend out of the way
cap_tab = 3;            // finger tab
assert(cap_anchor[1] >= usb_n + usbc_plug_h / 2 + 0.2, "the cover's anchor is in the way of the largest USB-C plug");

// ---- Button and whip, through the top, behind the board's top edge
btn_x = 40;
btn_y = 35;             // its lugs and wires clear the room under the board, its thread the clamp on the top edge
ant_x = 19;             // the nut and the whip's pad clear each other
ant_y = hub ? 34 : btn_y;   // hub: as far forward as the clamp allows
ant_panel = whip_thread_free - whip_nut_t - 0.9;   // 3.5 mm of plastic for the bulkhead thread, as on the loggers
ant_pad_d = 15;
ant_inside = ant_panel + 3;   // model only: SMA stack below the top
sma_body_d = 12; sma_body_l = 14;   // EST: bulkhead body and pigtail crimp inside; kept clear of the Heltec
btn_wire_room = 3;      // below the lugs, for the soldered wires to bend away
btn_below = btn_body_l - btn_cap_proud;   // 19.8 below the top's outer face, lugs included

// ---- LiPo: flat on the floor on foam tape, lead to the right, its top front edge clear of the room under the board
lipo_gap = 1;           // foam tape
lipo_z0 = wall + lipo_gap;
lipo_x0 = (W_out - lipo_l) / 2;
lipo_y0 = (lipo_z0 + lipo_t) * sa / ca - n_under / ca + 0.5;
D_out = hub ? ceil((ant_y + ant_pad_d / 2 + 0.3 + R) * 2) / 2 : ceil(max(lipo_y0 + lipo_w + 3.5,               // clear of the inside fillet at the back of the floor
                 btn_y + btn_nut_ac / 2 + 0.3 + R)     // the nut, at any angle, on the flat inside the top
             * 2) / 2;

// ---- PRG push-pin (hub), through the lid, in the board frame. The datasheet's V3.2 photo puts PRG 3.2 from the USB-C
// end and 4.6 from the J3 edge; its drawing says 4.5 and 4.75. The foot covers both.
// PRG is GPIO 0: held down at power-up the ESP32 waits for a download and the hub doesn't start. So at rest the foot
// must stay clear of the button, whose height is an estimate: prg_foot_z leaves 0.8 spare.
prg_u = heltec_l - 4.5; prg_v = 5.05;   // pin centre: midway between the lower rail and the USB-C receptacle
prg_h = 2;              // EST: top of the PRG button above the board; the drawing scales to about 1.6
prg_foot_z = prg_h + 0.8;   // foot's underside above the board, at rest
prg_foot = [7.2, 5.7];
prg_d = 4.6; prg_hole_d = 5.1;
prg_proud = 2.2;        // stands out of the lid by this much, so it can travel this far
prg_btn = [[heltec_l - 3.2, 4.6], [heltec_l - 4.5, 4.75]];   // the two positions given for PRG, for the clash checks

// ---- Shapes

// Rounded wedge: hull of spheres touching every face of the sharp shape, so with r < R it is the same shape
// shrunk by R - r. Where an edge meets the back or the front face it finishes in a 45 degree lip, so neither
// face's edge overhangs when printed on it (body on its back, lid on its front).
module rounded(r) {
    lip = r * (sqrt(2) - 1);
    pts = [[front_y(R, R), R], [D_out - R, R], [D_out - R, H_out - R], [front_y(H_out - R, R), H_out - R]];
    hull() for (x = [R, W_out - R], i = [0 : 3]) {
        p = pts[i];
        translate([x, p[0], p[1]]) sphere(r = r, $fn = 36);
        if (i == 1 || i == 2) translate([x, p[0] + r - 0.01, p[1]]) rotate([-90, 0, 0]) cylinder(r = lip, h = 0.01, $fn = 36);
        else translate([x, p[0] - (r - 0.01) * ca, p[1] + (r - 0.01) * sa]) rotate([90 - tilt, 0, 0]) cylinder(r = lip, h = 0.01, $fn = 36);
    }
}
// Inside: shifted forward and hulled so the opening is full size at the seam; top, base and sides stay put.
module cavity() { hull() { rounded(R - wall); translate([0, -3, 0]) rounded(R - wall); } }

module teardrop(d, cap = 0) {
    // 2D, point towards +y; cap > 0 flattens the point at y = cap
    intersection() {
        hull() { circle(d = d, $fn = 48); translate([0, d / 2 * sqrt(2)]) square(0.01, center = true); }
        if (cap > 0) translate([-d, -d]) square([2 * d, d + cap]); else translate([-d, -d]) square([2 * d, 3 * d]);
    }
}
module rrect_n(cx, cs, l, h, r, n0, n1) {
    // rounded rectangle centred on (x, s) = (cx, cs), extruded along n
    on_slope(cx, cs, n0) linear_extrude(height = n1 - n0) offset(r = r) square([l - 2 * r, h - 2 * r], center = true);
}

// Lid boss: an M3 insert pillar along -n from the seam, joined to the side wall by a gusset that slopes back to the
// wall, so it prints on its back without support.
module boss(p) {
    left = p[0] < W_out / 2;
    reach = (left ? p[0] : W_out - p[0]) - wall + boss_d / 2;   // the boss's far side from the inside wall
    hull() {
        on_slope(p[0], p[1], -lid_t - boss_l) cylinder(d = boss_d, h = boss_l + 0.01, $fn = 32);
        on_slope(left ? 0 : W_out - wall - 0.5, p[1] - boss_d / 2, -lid_t - boss_l - reach * 1.2) cube([wall + 0.5, boss_d, boss_l + reach * 1.2 + 0.01]);
    }
}
module lipo_ribs() {
    // at each end of the LiPo, back wall to near its front; the right one low, under the lead
    for (right = [false, true]) translate([right ? lipo_x0 + lipo_l + 0.5 : lipo_x0 - 0.5 - 2, lipo_y0 + 6, wall - 0.5])
        cube([2, D_out - wall - lipo_y0 - 6 + 0.5, 0.5 + lipo_gap + (right ? 2.5 : 6)]);
}
module ant_pad() { translate([ant_x, ant_y, H_out - ant_panel]) cylinder(d = ant_pad_d, h = ant_panel - wall + 0.5, $fn = 48); }

module mounts_raw() {
    for (p = screws) boss(p);
    if (!hub) lipo_ribs();
    ant_pad();
}
module solids_inside() { intersection() { rounded(R); front_slab(-200, -lid_t); mounts_raw(); } }
module mount_holes() {
    for (p = screws) {
        on_slope(p[0], p[1], -lid_t - insert_depth) cylinder(d = insert_d, h = insert_depth + 1, $fn = 32);
        on_slope(p[0], p[1], -lid_t - (bolt_depth - lid_t) - 3) cylinder(d = 3.2, h = bolt_depth, $fn = 24);
    }
}

// The hub's previews are rendered in full: OpenSCAD's quick preview draws stray slivers on its rounded shell.
module body() { if (hub) render(convexity = 6) body_raw(); else body_raw(); }
module body_raw() {
    difference() {
        union() {
            intersection() { rounded(R); front_slab(-200, -lid_t); }
            solids_inside();
        }
        difference() { cavity(); solids_inside(); }
        // shadow line at the seam
        intersection() { front_slab(-lid_t - reveal, -lid_t + 1); difference() { front_slab(-200, 200); rounded(R - reveal); } }
        mount_holes();
        // Heltec USB-C slot through the right-hand wall, open to the seam
        hull() for (s = [usb_s - usb_slot_l / 2 + usb_slot_r, usb_s + usb_slot_l / 2 - usb_slot_r], n = [usb_n - usb_slot_h / 2 + usb_slot_r, 2])
            on_slope(W_out - wall - 1, s, n) rotate([0, 90, 0]) cylinder(r = usb_slot_r, h = wall + 2, $fn = 24);
        // button: teardrop, its point towards the front so it prints back-down; the flat is 0.4 mm outside the hole, under the bezel and nut
        if (!hub) translate([btn_x, btn_y, H_out - wall - 1]) linear_extrude(height = wall + 2) rotate(180) teardrop(btn_thread_d + 0.4, cap = 8.6);
        // antenna bulkhead: round, so there is no gap round the thread
        translate([ant_x, ant_y, H_out - ant_panel - 1]) cylinder(d = whip_hole_d + 0.3, h = ant_panel + 2, $fn = 48);
    }
}

// The lid's cradle for the Heltec, in the board frame, from the board out to the lid's inside face (n = -lid_t).
lid_z = -lid_t - n_bot + 0.01;   // the lid's inside face, in the board frame
module along(u0, u1) { translate([u0, 0, 0]) rotate([90, 0, 90]) linear_extrude(height = u1 - u0) children(); }   // a (y, z) profile
module ledge() {
    along(ledge_u[0], ledge_u[1]) {
        polygon([[-grip_out - ledge_t, lid_z], [-grip_out, lid_z], [-grip_out, grip_out], [grip_in, -grip_in],
                 [grip_in, -grip_in - 0.8], [grip_in - 0.8, -grip_in - 1.6], [-grip_out - ledge_t, -grip_in - 1.6]]);
        // fills between the ledge's wall and the rail, short of the board
        translate([-grip_out - 0.01, heltec_pcb_t + rail_lift]) square([grip_out + rail_in + 0.02, lid_z - heltec_pcb_t - rail_lift]);
    }
}
module clamp_post() {
    u = clamp_x - bx0;
    difference() {
        union() {
            translate([u, clamp_post_y, 0]) cylinder(d = clamp_post_d, h = lid_z, $fn = 40);
            // web to the rail, clear of the clamp's lip
            translate([u - clamp_post_d / 2, heltec_w - pad_strip + 0.1, heltec_pcb_t + rail_lift + 0.4])
                cube([clamp_post_d, clamp_post_y - heltec_w + pad_strip - 0.1, lid_z - heltec_pcb_t - rail_lift - 0.4]);
        }
        translate([u, clamp_post_y, -1]) cylinder(d = insert_d, h = 1 + insert_depth, $fn = 32);
        translate([u, clamp_post_y, -1]) cylinder(d = 3.2, h = 1 + lid_z - 0.2, $fn = 24);
    }
}
// The clamp bar, a separate part, in the board frame. Symmetrical end for end.
module clamp() {
    u = clamp_x - bx0; w = heltec_w; out = grip_out + 0.6; ch = 0.8;
    difference() {
        union() {
            along(u - clamp_l / 2, u + clamp_l / 2)
                polygon([[w - grip_in, -grip_in], [w + grip_out, grip_out], [w + out, grip_out], [w + out, -clamp_t + ch],
                         [w + out - ch, -clamp_t], [w - grip_in, -clamp_t]]);
            // the tongue over the post, flared into the bar
            translate([0, 0, -clamp_t]) linear_extrude(height = clamp_t - clamp_heel) {
                hull() { translate([u, clamp_post_y]) circle(d = clamp_tongue_d, $fn = 40); translate([u - clamp_tongue_d / 2, w]) square([clamp_tongue_d, 1]); }
                polygon([[u - clamp_tongue_d / 2 - 3, w + 0.5], [u + clamp_tongue_d / 2 + 3, w + 0.5], [u + clamp_tongue_d / 2, w + out + 3], [u - clamp_tongue_d / 2, w + out + 3]]);
            }
            // heel
            intersection() {
                translate([u, clamp_post_y, -clamp_t]) cylinder(d = clamp_post_d, h = clamp_t, $fn = 40);
                translate([u - 10, clamp_post_y + screw_d / 2, -clamp_t]) cube([20, 10, clamp_t]);
            }
        }
        translate([u, clamp_post_y, -clamp_t - 1]) cylinder(d = screw_d, h = clamp_t + 3, $fn = 24);
        translate([u, clamp_post_y, -clamp_t - 0.01]) cylinder(d1 = csk_d, d2 = screw_d, h = (csk_d - screw_d) / 2, $fn = 32);
    }
}
// The USB-C cover, shut. Its own frame: a along the slot (s), b = n, c into the case from the wall's outside face.
module cap_anchor_part() {
    h = cap_anchor[0] - cap_anchor[1]; l = usb_slot_l + 0.2;   // 0.1 squeeze each side, so it stays put with the lid off
    translate([-usb_slot_l / 2 - cap_lap, cap_anchor[1], -cap_t]) cube([usb_slot_l + 2 * cap_lap, h, cap_t]);
    translate([-l / 2, cap_anchor[1], -0.01]) cube([l, h, wall + 0.12]);
    // lip behind the wall, sloped so it prints without support
    translate([0, cap_anchor[0], 0]) rotate([90, 0, 0]) linear_extrude(height = h)
        polygon([[-l / 2, wall + 0.1], [l / 2, wall + 0.1], [l / 2 + 0.7, wall + 0.5], [l / 2 + 0.7, wall + 0.8], [-l / 2 - 0.7, wall + 0.8], [-l / 2 - 0.7, wall + 0.5]]);
}
module cap_flap() {
    a0 = cap_anchor[1]; top = a0 - cap_hinge_l; bot = usb_n - usb_slot_h / 2; l = usb_slot_l - 0.2;
    d = wall + 0.8;       // the plug's middle, clear of the receptacle
    d2 = wall + 1.35;     // its short sides, either side of the receptacle, clear of the board's end
    w = usb_slot_l + 2 * cap_lap;
    module face() { hull() { translate([-l / 2, top - 1]) square([l, 1]); for (i = [-1, 1]) translate([i * (l / 2 - usb_slot_r), bot + 0.1 + usb_slot_r]) circle(r = usb_slot_r, $fn = 32); } }
    // hinge, a (b, c) profile: flush with the outer face, ramped at both ends
    translate([-w / 2, 0, 0]) rotate([90, 0, 90]) linear_extrude(height = w)
        polygon([[a0 + 0.01, -cap_t], [a0 + 0.01, 0], [a0, 0], [a0 - cap_hinge_r, -cap_t + cap_hinge_t],
                 [top + cap_hinge_r, -cap_t + cap_hinge_t], [top, 0], [top - 0.01, 0], [top - 0.01, -cap_t]]);
    // flap with its finger tab, thinned underneath at the tip for a fingernail
    difference() {
        translate([0, 0, -cap_t]) linear_extrude(height = cap_t) offset(r = -1.5, $fn = 32) offset(r = 1.5, $fn = 32) {   // rounds the tab's inside corners
            hull() { translate([-w / 2, top - 1]) square([w, 1]);
                     for (i = [-1, 1]) translate([i * (w / 2 - 2), bot - cap_lap + 2]) circle(r = 2, $fn = 32); }
            hull() for (i = [-1, 1], y = [0, -cap_lap - cap_tab + 2]) translate([i * 3, bot + y]) circle(r = 2, $fn = 32);
        }
        translate([-10, bot - cap_lap - cap_tab, -0.6]) rotate([18, 0, 0]) translate([0, -5, 0]) cube([20, 5 + 1.9, 3]);
    }
    // plug, its bottom sloped to swing clear of the slot, with a snap bead along each short side
    b0 = bot + 2.1; b1 = top - 0.2;   // the beads, along the short sides
    difference() {
        union() {
            translate([0, 0, -0.01]) linear_extrude(height = d) face();
            for (i = [-1, 1]) {
                translate([i * (l / 2 - cap_side / 2) - cap_side / 2, b0, 0]) cube([cap_side, b1 - b0, d2]);
                hull() {
                    translate([i * (l / 2 - 0.5) - 0.5, b0, wall - cap_pull]) cube([1, b1 - b0, d2 - wall + cap_pull]);
                    translate([i * (usb_slot_l / 2 + cap_bead - 0.5) - 0.5, b0 + 0.3, wall + 0.5]) cube([1, b1 - b0 - 0.6, 0.1]);
                }
            }
        }
        translate([-l / 2 + cap_side, bot + 2.4, 0.6]) cube([l - 2 * cap_side, top - bot - 3.8, d2]);
        translate([-l, bot, 0.6]) rotate([-20, 0, 0]) translate([0, -10, 0]) cube([2 * l, 10, 15]);
    }
}
module cap() { cap_anchor_part(); cap_flap(); }
// The PRG push-pin, in the board frame, at rest: its foot is trapped between the lid and the Heltec.
module prg_pin() {
    top = -lid_t - n_top;                 // the lid's inside face above the board's top face
    translate([prg_u, prg_v, heltec_pcb_t]) {
        translate([0, 0, prg_foot_z]) linear_extrude(height = top - prg_foot_z - 0.05)
            offset(r = 0.8, $fn = 24) square([prg_foot[0] - 1.6, prg_foot[1] - 1.6], center = true);
        translate([0, 0, top - 0.1]) cylinder(d = prg_d, h = 0.1 + lid_t + prg_proud - 0.6, $fn = 40);
        translate([0, 0, top + lid_t + prg_proud - 0.6]) cylinder(d1 = prg_d, d2 = prg_d - 1.2, h = 0.6, $fn = 40);
    }
}
module prg_button() { for (p = prg_btn) translate([p[0] - 1.5, p[1] - 1.5, heltec_pcb_t]) cube([3, 3, prg_h]); }
module on_usb_wall() { multmatrix(M_slope) multmatrix([[0, 0, -1, W_out], [1, 0, 0, usb_s], [0, 1, 0, 0], [0, 0, 0, 1]]) children(); }
module place_cap() { on_usb_wall() cap(); }
module place_clamp() { on_board() clamp(); }
// A rail in the board frame, stop to stop: on the pads over `press`, rail_lift above the board elsewhere.
module rail(y0, press) {
    h = -lid_t - n_top + 0.01;   // board's top face to the lid's inside face
    for (seg = [[-fit - 0.01, press[0] + 0.01, rail_lift], [press[0], press[1], 0], [press[1] - 0.01, heltec_l + fit + 0.01, rail_lift]])
        translate([seg[0], y0, heltec_pcb_t + seg[2]]) cube([seg[1] - seg[0], rail_w, h - seg[2]]);
}
module cradle() {
    h = -lid_t - n_top + 0.01;
    on_board() {
        rail(rail_in, rail_j3);
        rail(heltec_w - pad_strip, rail_j2);
        // end stops, at the corners, where the rails turn down past the board's ends; the pigtail and the USB-C
        // pass between them
        for (x = [-fit - stop_t, heltec_l + fit], y = [0, heltec_w - stop_s])
            translate([x, y, -1]) cube([stop_t, stop_s, 1 + heltec_pcb_t + h]);
        ledge();
        clamp_post();
    }
}

module lid_cuts() {
    // shadow line at the seam
    intersection() { front_slab(-lid_t - 1, -lid_t + reveal); difference() { front_slab(-200, 200); rounded(R - reveal); } }
    // countersunk M3 bolts
    for (p = screws) {
        on_slope(p[0], p[1], -lid_t - 1) cylinder(d = screw_d, h = lid_t + 2, $fn = 24);
        on_slope(p[0], p[1], -(csk_d - screw_d) / 2) cylinder(d1 = screw_d, d2 = csk_d, h = (csk_d - screw_d) / 2 + 0.01, $fn = 32);
        on_slope(p[0], p[1], 0) cylinder(d = csk_d, h = 1, $fn = 32);
    }
    // window with a chamfered bezel, and the pocket for the pane behind it
    rrect_n(win_x, win_s, win_l, win_h, 1.5, -lid_t - 1, 1);
    hull() {
        rrect_n(win_x, win_s, win_l, win_h, 1.5, -win_chamfer, -win_chamfer + 0.01);
        rrect_n(win_x, win_s, win_l + 2 * win_chamfer, win_h + 2 * win_chamfer, 1.5 + win_chamfer, 0, 0.5);
    }
    rrect_n(win_x, win_s, pc_l, pc_h, 1, -lid_t - 0.01, -lid_t + pc_t);
    // PRG push-pin, with a small chamfer at the face
    if (hub) {
        on_slope(bx0 + prg_u, bs0 + prg_v, -lid_t - 1) cylinder(d = prg_hole_d, h = lid_t + 2, $fn = 40);
        on_slope(bx0 + prg_u, bs0 + prg_v, -0.4) cylinder(d1 = prg_hole_d, d2 = prg_hole_d + 1, h = 0.5, $fn = 40);
    }
    if (label != "") on_slope(win_x, win_s - win_h / 2 - 7, -0.6) linear_extrude(height = 1)
        text(label, size = 4.5, font = "Liberation Sans:style=Bold", halign = "center", valign = "center", spacing = 1.35);
}
module lid_shell() { intersection() { rounded(R); front_slab(-lid_t, 50); } }
module lid_plate_raw() { difference() { lid_shell(); lid_cuts(); } }
module lid_raw() { difference() { union() { lid_shell(); cradle(); } lid_cuts(); } }
module lid_plate() { if (hub) render(convexity = 6) lid_plate_raw(); else lid_plate_raw(); }
module lid() { if (hub) render(convexity = 6) lid_raw(); else lid_raw(); }

// ---- Parts in place
// The Heltec with no headers, in the board frame: OLED up, USB-C at +x.
module heltec_bare() {
    color("#f2f2f2") cube([heltec_l, heltec_w, heltec_pcb_t]);
    color("#111") translate([heltec_l - oled_far, (heltec_w - oled_w) / 2, heltec_pcb_t]) cube([oled_l, oled_w, oled_h]);
    color("silver") translate([heltec_l - 7.5, (heltec_w - usbc_w) / 2, heltec_pcb_t]) cube([8, usbc_w, usbc_h]);
}
// keep-outs, not parts: the OLED side at the USB-C end, and the room under the board, both inside the pad strips
module heltec_keepout() {
    inset = pad_strip + 0.35;
    u0 = heltec_l - oled_far + oled_l;
    translate([u0, inset, heltec_pcb_t]) cube([heltec_l - u0, heltec_w - 2 * inset, top_parts]);
    translate([0, inset, -under_room]) cube([heltec_l, heltec_w - 2 * inset, under_room]);
}
module place_heltec() { on_board() heltec_bare(); }
module place_keepout() { on_board() heltec_keepout(); }
module place_lipo() { translate([lipo_x0, lipo_y0, lipo_z0]) lipo(); }   // 40 along x, 25 deep, 10 high, lead to the right
module place_button() { translate([btn_x, btn_y, H_out]) button(wall); }
// the nut at any angle; 0.02 below the top's inside face, which the faceted spheres leave about 0.01 low
module btn_nut_turn() { translate([btn_x, btn_y, H_out - wall - btn_nut_t - 0.02]) cylinder(d = btn_nut_ac, h = btn_nut_t, $fn = 48); }
module btn_wires() { translate([btn_x, btn_y, H_out - btn_below - btn_wire_room]) cylinder(d = 12, h = btn_wire_room, $fn = 32); }   // keep-out
module sma_inside() { translate([ant_x, ant_y, H_out - ant_panel - sma_body_l]) cylinder(d = sma_body_d, h = sma_body_l, $fn = 32); }  // keep-out
module place_whip() { translate([ant_x, ant_y, H_out - ant_panel - ant_inside + whip_sma_l]) whip(); }
module usb_plug() {
    // keep-out: the largest overmould in the USB-C spec, butted against the receptacle face
    on_slope(usb_face_x, usb_s, usb_n) rotate([0, 90, 0]) linear_extrude(height = 30) square([usbc_plug_h, usbc_plug_w], center = true);
}
module all_parts() {
    if (!hub) color("#444") place_cap();
    place_heltec(); color("#d35400") place_clamp(); place_whip();
    if (hub) color("#d35400") on_board() prg_pin(); else { place_lipo(); place_button(); }
}

// Print orientation: body on its back; lid on its outer face.
module print_part() {
    if (show == "print_body") translate([0, 0, D_out]) rotate([-90, 0, 0]) body();
    if (show == "print_cap") translate([0, -usb_n, cap_t]) cap();
    if (show == "print_clamp") translate([bx0 - clamp_x, -heltec_w, clamp_t]) clamp();
    if (show == "print_prg") translate([-prg_u, -prg_v, -heltec_pcb_t - prg_foot_z]) prg_pin();
    if (show == "print_lid") multmatrix([[1, 0, 0, 0], [0, -sa, -ca, 0], [0, ca, -sa, 0], [0, 0, 0, 1]]) lid();
}
// The lid seen from inside: outer face down, s up the page, x mirrored.
module lid_inside_frame() { multmatrix([[-1, 0, 0, W_out], [0, sa, ca, 0], [0, ca, -sa, 0], [0, 0, 0, 1]]) children(); }

// Label anchors for the layout image, [text, [[u, w], ...]]. Front views: u = W_out - x (make_views.py counts u
// from the right), w = z. Lid from inside: u = x - lid_x0 (mirrored), w = s - lid_s0.
function U(x) = W_out - x;
function board_xz(u, v, w) = [U(bx0 + u), yz(bs0 + v, n_bot + w)[1]];
lid_d = sqrt(R * R - (R - lid_t) * (R - lid_t));   // the edge spheres' reach at the lid's inside face
lid_x0 = R - lid_d;
lid_s0 = sn(front_y(R, R), R)[0] - lid_d;
lid_s1 = sn(front_y(H_out - R, R), H_out - R)[0] + lid_d;
function L(x, s) = [x - lid_x0, s - lid_s0];
layout_parts = hub ? [
    ["Heltec, no carrier: clamped into the lid, OLED behind the window", [board_xz(heltec_l / 2 + oled_view_dx, heltec_w / 2 + oled_view_dy, heltec_pcb_t + oled_h)]],
    ["Heltec USB-C, through the right-hand wall: power and flashing", [board_xz(heltec_l - 1, heltec_w / 2, heltec_pcb_t)]],
    ["Push-pin over PRG: wakes the screen", [board_xz(prg_u, prg_v, heltec_pcb_t + 6)]],
    ["Whip bulkhead, in the top", [[U(ant_x), H_out - 6]]],
] : [
    ["Heltec, no carrier: clamped into the lid, OLED behind the window", [board_xz(heltec_l / 2 + oled_view_dx, heltec_w / 2 + oled_view_dy, heltec_pcb_t + oled_h)]],
    ["Heltec USB-C, through the right-hand wall: charge and flash with the case shut", [board_xz(heltec_l - 1, heltec_w / 2, heltec_pcb_t)]],
    ["Button wire to J3-18 (GPIO 7), soldered under the Heltec", [board_xz(pin_u, 1.32, 0)]],
    ["Button wire to J3-1 (GND), soldered under the Heltec", [board_xz(heltec_l - pin_u, 1.32, 0)]],
    ["LiPo 1000 mAh, flat on the floor behind the Heltec", [[U(lipo_x0 + 6), lipo_z0 + 5]]],
    ["Button, in the top", [[U(btn_x), H_out - 8]]],
    ["Whip bulkhead, in the top", [[U(ant_x), H_out - 6]]],
];
layout_mounts = [
    for (p = screws) ["Lid: M3 heat-set insert", [[U(p[0]), yz(p[1], -lid_t)[1]]]],
    ["Heltec USB-C slot, open to the lid", [[U(W_out - wall / 2), yz(usb_s, usb_n)[1]]]],
    ["Antenna hole, 3.5 mm of plastic", [[U(ant_x), H_out - 2]]],
    if (!hub) ["Button hole", [[U(btn_x), H_out - 2]]],
];
layout_lid = [   // one anchor each, so the leader lines don't cross; the text gives the count
    ["Countersunk M3 bolt holes (4)", [L(screws[3][0], screws[3][1])]],
    ["Clamp bar and its M3 bolt: wedge the upper edge", [L(clamp_x + 9, bs1 + 0.4)]],
    ["Fixed ledge: wedges the lower edge", [L(bx0 + ledge_u[1] - 4, bs0 - 1.5)]],
    ["End stops (4), beside the board's ends", [L(bx1 + 0.8, bs0 + 1)]],
    ["Rails: the pin pads rest on these; they turn into the end stops", [L(bx0 + 4.5, bs1 - 0.9)]],
    ["Window; the 31 x 17.6 x 1 pane bonds into a pocket round it", [L(win_x - win_l / 2 + 2, win_s - 2)]],
    if (hub) ["Push-pin over PRG: drop it in before the Heltec", [L(bx0 + prg_u, bs0 + prg_v)]],
];
if (show == "echo_layout") {
    echo(layout_parts = layout_parts); echo(layout_mounts = layout_mounts); echo(layout_lid = layout_lid);
    echo(extent = [W_out, H_out]); echo(extent_inside = [W_out, H_out + (hub ? 0 : btn_cap_proud)]);
    echo(extent_lid_inside = [W_out - 2 * lid_x0, lid_s1 - lid_s0]);
    echo(size = [W_out, D_out, H_out]); echo(board_s = [bs0, bs1]); echo(lipo_y = [lipo_y0, lipo_y0 + lipo_w]);
    echo(top_flat = [front_y(H_out - R, R), D_out - R]);
}

module scene() {
    print_part();
    if (show == "mounts") {
        color("#e8e4dc") body();
        // render(): the preview's own intersection of these with the big hull shows the whole back wall in orange
        color("#d35400") translate([0, -0.05, 0]) render() difference() { intersection() { solids_inside(); rounded(R - wall + 0.05); } mount_holes(); }
    }
    if (show == "lid_inside") lid_inside_frame() { color("#e8e4dc") lid_plate(); color("#d35400") render() difference() { cradle(); lid_cuts(); } color("#2471a3") place_clamp(); if (hub) color("#2471a3") on_board() prg_pin(); }
    if (show == "inside") { color("#e8e4dc") body(); place_heltec(); if (hub) color("#d35400") on_board() prg_pin(); else { place_lipo(); place_button(); } }
    if (show == "all" || show == "body" || show == "shell") color("#e8e4dc") body();
    if (show == "all" || show == "lid" || show == "shell") color("#f2efe9") lid();
    if (show == "all" || show == "parts") all_parts();
    // Clash checks: each must render empty, or touching only. make_views.py runs them.
    if (show == "clash_body_heltec") intersection() { body(); union() { place_heltec(); place_keepout(); } }
    if (show == "clash_lid_heltec") intersection() { lid(); union() { place_heltec(); place_keepout(); } }
    if (show == "clash_clamp_parts") intersection() { place_clamp(); union() { body(); lid(); place_heltec(); place_keepout(); sma_inside(); if (!hub) { place_lipo(); place_button(); btn_nut_turn(); btn_wires(); } } }
    // the lid going on: the lid, clamp and Heltec part-way out along the slope's normal
    if (show == "clash_closing") for (d = [1.5 : 1.5 : 21]) intersection() {
        on_slope(0, 0, d) multmatrix([[1, 0, 0, 0], [0, sa, ca, 0], [0, -ca, sa, 0], [0, 0, 0, 1]]) { cradle(); place_clamp(); place_heltec(); }
        union() { body(); place_cap(); sma_inside(); if (!hub) { place_lipo(); place_button(); btn_nut_turn(); } }
    }
    // the Heltec going in: its J3 edge under the ledge, then rocked down onto the rails, the
    // edge sliding along the ledge as it goes
    if (show == "clash_rocking") intersection() {
        lid();
        for (a = [3 : 3 : 24]) on_board() translate([0, 0, heltec_pcb_t - 0.02]) translate([0, heltec_pcb_t * (sin(a) + cos(a) - 1) + 0.02, 0]) rotate([-a, 0, 0]) translate([0, 0, -heltec_pcb_t]) heltec_bare();
    }
    if (show == "clash_cap_parts") intersection() { place_cap(); union() { body(); lid(); place_heltec(); place_clamp(); } }
    if (show == "clash_cap_usb_plug") intersection() { on_usb_wall() cap_anchor_part(); usb_plug(); }
    if (show == "clash_body_lipo") intersection() { body(); place_lipo(); }
    if (show == "clash_lipo_heltec") intersection() { place_lipo(); union() { place_heltec(); place_keepout(); lid(); } }
    if (show == "clash_body_button") intersection() { body(); union() { place_button(); btn_nut_turn(); } }
    if (show == "clash_lid_button") intersection() { lid(); union() { place_button(); btn_nut_turn(); btn_wires(); } }
    if (show == "clash_button_heltec") intersection() { union() { place_button(); btn_wires(); } union() { place_heltec(); place_keepout(); } }
    if (show == "clash_sma_inside") intersection() { sma_inside(); union() { place_heltec(); place_keepout(); body(); lid(); } }
    if (show == "clash_usb_plug") intersection() { usb_plug(); union() { body(); lid(); place_heltec(); } }
    // the push-pin: at rest it touches nothing, PRG least of all; pressed, it reaches PRG but nothing else
    if (show == "clash_prg_rest") intersection() { on_board() prg_pin(); union() { lid(); body(); place_heltec(); place_clamp(); on_board() prg_button(); } }
    if (show == "clash_prg_pressed") intersection() { on_board() translate([0, 0, -prg_proud]) prg_pin(); union() { lid(); body(); place_heltec(); place_clamp(); } }
    if (show == "clash_body_lid") intersection() { body(); lid(); }
}

if (section) difference() { scene(); translate([-5, -50, -50]) cube([W_out / 2 + 5, D_out + 100, H_out + 150]); } else scene();
