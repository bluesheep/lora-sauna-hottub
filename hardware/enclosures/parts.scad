// Reference models of the logger parts, for sizing the case. `role` picks the carrier.
// Not printable parts: use them to subtract from, or check clearance against, the case.
//
// Origin: carrier board bottom-left corner (column A end, row 01 side), z = 0 at the
// underside of the carrier. X runs A -> X (towards the Heltec's USB-C), Y runs row 01 -> 10,
// Z up from the carrier. Same orientation as the perfboard diagrams, component side up.
//
// Source of each size is in the comment. "EST" = estimated from the bench photos
// (2026-10-25), measure the part before committing a case to it.
//
// Preview:  openscad hardware/enclosures/parts.scad
// STL:      openscad -o parts.stl hardware/enclosures/parts.scad

$fn = 48;
pitch = 2.54;
role = "sauna";        // "sauna" or "hottub"
hottub = role == "hottub";

// ---- Carrier perfboard. Sauna: 30 x 70 mm, holes A-X (24) by 01-10 (10). Hot tub: 40 x 60 mm, A-T (20) by 01-14 (14)
carrier_l = hottub ? 60 : 70;
carrier_w = hottub ? 40 : 30;
carrier_t = 1.6;       // EST, standard
carrier_cols = hottub ? 20 : 24;
carrier_rows = hottub ? 14 : 10;
// Hole centre of column c (1 = A) and row r (1 = 01), centred on the board.
function hx(c) = (carrier_l - (carrier_cols - 1) * pitch) / 2 + (c - 1) * pitch;
function hy(r) = (carrier_w - (carrier_rows - 1) * pitch) / 2 + (r - 1) * pitch;

// ---- Female 1 x 18 socket strip, two on the carrier. Sauna: J2 row 10, J3 row 01, columns G-X. Hot tub: J2 row 14, J3 row 05, columns C-T
sock_col = hottub ? 3 : 7;   // leftmost socket column; pin 18 is here, pin 1 is 17 columns on
sock_j2 = hottub ? 14 : 10;
sock_j3 = hottub ? 5 : 1;
socket_h = 8.5;        // docs/11
pin_spacer = 2.54;     // black plastic spacer on each board's male header: board floats this far above the socket/header
// ---- Heltec WiFi LoRa 32 V3.2 (datasheet): 50.2 x 25.5 x 10.2
heltec_l = 50.2;
heltec_w = 25.5;
heltec_h = 10.2;
heltec_pcb_t = 1.6;    // EST
usbc_w = 8.94;         // USB-C receptacle shell, standard
usbc_h = 3.26;         // standard
usbc_plug_w = 12.35;   // largest plug overmould in the USB-C spec: size the case hole to this
usbc_plug_h = 6.5;
oled_l = 33.28;        // datasheet, OLED module (27.28 is the active glass)
oled_w = 18.56;        // datasheet
oled_h = hottub ? 5.5 : 5;   // datasheet. Hot tub: side photo (2026-11-04) reads about 18.1 from the carrier's top face to the OLED top, against 17.6 here
oled_far = hottub ? 49.7 : 48.1;   // far edge of the OLED module from the USB-C end. Hot tub: top photo (2026-11-04), flush with the board's far end
oled_view_dx = -7.2;   // centre of the OLED's viewing area from the Heltec's centre, towards pin 18 (top photo, about +/-0.5)
oled_view_dy = -1.9;   // and towards J3: the module's ribbon end takes up the J2 side
// ---- MAX31865 breakout (purple clone). Board size ~24 x 28 mm (user); the rest EST
mx_l = 28;             // header edge to terminal edge; user confirmed 28 with calipers (clone, not Adafruit's size)
mx_w = 24;             // along the header
mx_header_col = 2;     // column the breakout's header is soldered in: B on the as-built carrier (the diagrams show A)
mx_t = 1.6;
mx_header_h = 8.5;     // EST, the board stands on its header
mx_term_h = 8.5;       // screw terminal blocks, stock part, user read ~8.5 with a ruler
mx_term_l = 7;         // depth, user read ~7 with a ruler
mx_term_w = 7;         // 2 poles x 3.5 mm pitch (pitch from the photo)
// ---- JST-XH 2-pin vertical socket, 2.5 mm pitch
xh_l = 5.0;            // along the pin row
xh_w = 5.75;
xh_h = 7.0;
// ---- Button: 16 mm metal momentary, from the supplier drawing
btn_thread_d = 16;
btn_nut_af = 19;       // across flats
btn_nut_ac = 21.7;     // across corners
btn_nut_t = 3.0;       // EST
btn_cap_d = 11.6;
btn_cap_proud = 3.7;   // drawing: 3.7 (and a 2 mm step). My reading, check against the part
btn_body_l = 23.5;     // overall, front of the cap to the ends of the screw lugs (user confirmed it includes the lugs)
btn_lug_l = 4;         // EST, part of the 23.5
// ---- LiPo 102540 (label): 10 x 25 x 40 mm
lipo_t = 10;
lipo_w = 25;
lipo_l = 40;
lipo_lead = 40;        // EST, lead and SH1.25 plug length

module carrier() {
    color("#2e8b57") difference() {
        cube([carrier_l, carrier_w, carrier_t]);
        for (c = [1:carrier_cols], r = [1:carrier_rows])
            translate([hx(c), hy(r), -1]) cylinder(d = 1, h = carrier_t + 2, $fn = 12);
    }
}

module socket_strip(row) {
    color("#222") translate([hx(sock_col) - pitch / 2, hy(row) - pitch / 2, carrier_t])
        cube([18 * pitch, pitch, socket_h]);
}

// Heltec on the two sockets, OLED up, USB-C at the +X end.
module heltec() {
    z0 = carrier_t + socket_h;
    cx = (hx(sock_col) + hx(sock_col + 17)) / 2;
    cy = (hy(sock_j3) + hy(sock_j2)) / 2;
    pcb_z = pin_spacer;
    color("#222") translate([0, 0, 0]) for (r = [sock_j3, sock_j2]) translate([hx(sock_col) - cx + heltec_l / 2 - pitch / 2, hy(r) - cy + heltec_w / 2 - pitch / 2, 0]) cube([18 * pitch, pitch, pin_spacer]);
    translate([cx - heltec_l / 2, cy - heltec_w / 2, z0]) {
        color("#f2f2f2") translate([0, 0, pcb_z]) cube([heltec_l, heltec_w, heltec_pcb_t]);
        // OLED module: 33.28 x 18.56, its far edge oled_far from the USB-C end (USB-C is at +X)
        color("#111") translate([heltec_l - oled_far, (heltec_w - oled_w) / 2, pcb_z + heltec_pcb_t])
            cube([oled_l, oled_w, oled_h]);
        color("silver") translate([heltec_l - 7.5, (heltec_w - usbc_w) / 2, pcb_z + heltec_pcb_t])
            cube([8, usbc_w, usbc_h]);                                        // USB-C, on the OLED face
    }
}

module jst_xh(c, r) {
    // pins in rows r and r+1 of column c, long side along Y
    color("#f4f4f0") translate([hx(c) - xh_w / 2, hy(r) - 1.25 - 0.4, carrier_t])
        cube([xh_w, xh_l, xh_h]);
}

// Breakout standing on a header in column mx_header_col (B as built), rows 02-09, overhanging the A edge.
module max31865() {
    translate([hx(mx_header_col), 0, 0]) {
        color("#222") translate([-1.3, hy(2) - 1.3, carrier_t]) cube([2.6, 7 * pitch + 2.6, mx_header_h]);
        color("#222") translate([-1.3, hy(2) - 1.3, carrier_t + mx_header_h]) cube([2.6, 7 * pitch + 2.6, pin_spacer]);
        z = carrier_t + mx_header_h + pin_spacer;
        // board: header edge at its +X side, hangs towards -X
        color("#6a1b9a") translate([-mx_l + 2, (carrier_w - mx_w) / 2, z]) cube([mx_l, mx_w, mx_t]);
        // two 2-way screw blocks at the far (-X) edge
        color("#2e9e4f") for (k = [0, 1])
            translate([-mx_l + 2 - 1, (carrier_w - 2 * mx_term_w) / 2 + k * mx_term_w, z + mx_t])
                cube([mx_term_l, mx_term_w, mx_term_h]);
    }
}

// n-way JST-XH with its pins along row r, starting at column c
module jst_xh_row(c, r, n) {
    color("#f4f4f0") translate([hx(c) - 2.45, hy(r) - xh_w / 2, carrier_t])
        cube([(n - 1) * 2.5 + 4.9, xh_w, xh_h]);
}

// Hot tub strip, rows 01-04, as built (top photo, 2026-11-04): two 3-way sockets on row 03, the button in B and C
// with D empty, the M8 in N, O and P; R1 flat below row 01.
module hottub_strip() {
    jst_xh_row(2, 3, 3);
    jst_xh_row(14, 3, 3);
    color("#d8b98a") translate([hx(8), 1.9, carrier_t + 1.2]) rotate([0, 90, 0]) cylinder(d = 2.4, h = 6.5);
}

module carrier_assembly() {
    carrier();
    socket_strip(sock_j2);
    socket_strip(sock_j3);
    heltec();
    if (hottub) hottub_strip();
    else {
        max31865();
        jst_xh(4, 2);
    }
}

// Button seated in a panel of thickness t. Axis along +Z from the panel's outer face
// (z = 0 is the outer face, cap protrudes to +Z, body goes to -Z).
module button(t = 3) {
    color("#222") {
        translate([0, 0, btn_cap_proud - 2]) cylinder(d = 19, h = 2);          // bezel step, EST
        translate([0, 0, -btn_body_l + btn_cap_proud + btn_lug_l]) cylinder(d = btn_thread_d, h = btn_body_l - btn_cap_proud - btn_lug_l);
        translate([0, 0, -t - btn_nut_t]) cylinder(d = btn_nut_ac, h = btn_nut_t, $fn = 6);   // nut, inside
    }
    color("#bbb") cylinder(d = btn_cap_d, h = btn_cap_proud);
    color("gold") translate([-3, -1, -btn_body_l + btn_cap_proud]) cube([6, 2, btn_lug_l]);   // lugs, end of the 23.5
}

// SH1.25 LiPo, 102540: lies flat; lead leaves from one short end.
module lipo() {
    color("#b0b8c0") cube([lipo_l, lipo_w, lipo_t]);
    color("red") translate([lipo_l, lipo_w / 2, lipo_t / 2]) rotate([0, 90, 0]) cylinder(d = 3, h = lipo_lead);
}

// Whip antenna with its mated SMA stack, as on the bench build. Read off a ruler photo
// (2026-10-25), about +/-1 mm: body 9 x 52, hex and bulkhead nut ~8.6 across, stack ~18, whole ~70.
whip_d = 9;
whip_l = 52;
whip_sma_d = 8.6;
whip_sma_l = 18;
whip_hole_d = 6.5;     // bulkhead SMA thread, user confirmed ~6.5: case hole (add clearance)
whip_thread_l = 11;    // bulkhead SMA thread length (user measured)
whip_thread_free = 6.2; // thread left for the case wall and nut once the aerial is screwed fully on
whip_nut_t = 1.8;      // bulkhead nut thickness
module whip() {
    color("#111") cylinder(d = whip_d, h = whip_l);
    color("gold") translate([0, 0, -whip_sma_l]) cylinder(d = whip_sma_d, h = whip_sma_l, $fn = 6);
}

// ---- Panel-mount USB-C, charge only, 2 wires (supplier drawing). Reading of the drawing, so check
// the shell height and the hole diameter against the part.
pusb_flange_l = 19;    // overall, end to end (user confirmed from the drawing)
pusb_flange_w = 5.2;
pusb_flange_t = 2;
pusb_hole_pitch = 14.5; // M2 screws at 14.5 mm centres (user confirmed)
pusb_hole_d = 2.2;      // EST
pusb_shell_l = 10.6;
pusb_shell_w = 4.5;     // EST, from the front view
pusb_body_d = 9.5;      // depth behind the front face
pusb_tail_d = 11.5;     // to the end of the solder tails
pusb_wire_l = 56;
// z = 0 is the outer face of the panel, the connector goes to -Z.
module panel_usbc() {
    color("#222") difference() {
        translate([-pusb_flange_l / 2, -pusb_flange_w / 2, -pusb_flange_t]) cube([pusb_flange_l, pusb_flange_w, pusb_flange_t]);
        for (sx = [-1, 1]) translate([sx * pusb_hole_pitch / 2, 0, -pusb_flange_t - 1]) cylinder(d = pusb_hole_d, h = pusb_flange_t + 2, $fn = 16);
    }
    color("#222") translate([-pusb_shell_l / 2, -pusb_shell_w / 2, -pusb_body_d]) cube([pusb_shell_l, pusb_shell_w, pusb_body_d]);
    color("silver") translate([-pusb_shell_l / 2, -pusb_shell_w / 2, -0.01]) cube([pusb_shell_l, pusb_shell_w, 0.01]);
    color("gold") for (sx = [-1, 1]) translate([sx * 2 - 0.4, -0.4, -pusb_tail_d]) cube([0.8, 0.8, pusb_tail_d - pusb_body_d]);
}

// ---- M8 cable (hardwired, leaves the case through a hole in the bottom face)
m8_cable_d = 4;         // user: 4 mm outside diameter. Hole = this plus clearance, or the gland's thread size
module m8_cable(l = 60) {
    color("#222") cylinder(d = m8_cable_d, h = l);
}

// ---- Layout for a quick look: carrier assembly, then the loose parts in rows below and to the side.
// case.scad includes this file and sets parts_layout = false after the include.
parts_layout = true;
if (parts_layout) {
    carrier_assembly();
    translate([0, -40, 0]) lipo();
    translate([65, -25, 0]) button();
    translate([110, -25, 0]) rotate([90, 0, 0]) panel_usbc();
    translate([-20, -75, whip_sma_d / 2]) rotate([0, 90, 0]) whip();
    translate([60, -75, m8_cable_d / 2]) rotate([0, 90, 0]) m8_cable(60);
}
