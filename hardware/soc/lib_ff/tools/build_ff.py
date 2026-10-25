#!/usr/bin/env python3
"""Generate pdap_ff footprints. Every number is from the cited datasheet (see README)."""
import os, math
OUT=os.path.join(os.path.dirname(__file__),'..','pdap_ff.pretty')
def r2(v): return round(v,3)
def ceil01(v): return math.ceil(v*100-1e-6)/100
def fp(name, descr, tags, body, pads, holes=(), cy_clear=0.25, height=None, pin1=None, model=True):
    bx,by=body
    L=[f'(footprint "{name}"','\t(version 20240108)','\t(generator "pdap_ff_build")','\t(generator_version "1.0")','\t(layer "F.Cu")',
       f'\t(descr "{descr}")',f'\t(tags "{tags}")','\t(attr smd)']
    # extents
    xs=[abs(p[1])+p[3]/2 for p in pads]+[bx/2]+[abs(h[0])+h[2]/2 for h in holes]
    ys=[abs(p[2])+p[4]/2 for p in pads]+[by/2]+[abs(h[1])+h[2]/2 for h in holes]
    cx=ceil01(max(xs)+cy_clear); cyy=ceil01(max(ys)+cy_clear)
    L.append(f'\t(property "Reference" "REF**" (at 0 {r2(-cyy-0.8)} 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))')
    L.append(f'\t(property "Value" "{name}" (at 0 {r2(cyy+0.8)} 0) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))')
    L.append('\t(property "Footprint" "" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))')
    L.append('\t(property "Datasheet" "" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))')
    L.append(f'\t(property "Description" "{descr}" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))')
    # silk: top & bottom body lines offset 0.11, trimmed to stay >=0.2 from copper
    so=0.11; sy=by/2+so; sx=bx/2+so
    L.append(f'\t(fp_line (start {r2(-sx)} {r2(-sy)}) (end {r2(sx)} {r2(-sy)}) (stroke (width 0.12) (type solid)) (layer "F.SilkS"))')
    L.append(f'\t(fp_line (start {r2(-sx)} {r2(sy)}) (end {r2(sx)} {r2(sy)}) (stroke (width 0.12) (type solid)) (layer "F.SilkS"))')
    # side silk where clear of pads (only if pads don't reach x=sx)
    padx=max(abs(p[1])+p[3]/2 for p in pads)
    if padx < sx-0.26:
        for s in (-1,1):
            L.append(f'\t(fp_line (start {r2(s*sx)} {r2(-sy)}) (end {r2(s*sx)} {r2(sy)}) (stroke (width 0.12) (type solid)) (layer "F.SilkS"))')
    if pin1: 
        (x1,y1,x2,y2)=pin1
        L.append(f'\t(fp_line (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.12) (type solid)) (layer "F.SilkS"))')
    L.append(f'\t(fp_rect (start {r2(-bx/2)} {r2(-by/2)}) (end {r2(bx/2)} {r2(by/2)}) (stroke (width 0.1) (type solid)) (fill no) (layer "F.Fab"))')
    L.append(f'\t(fp_rect (start {-cx} {-cyy}) (end {cx} {cyy}) (stroke (width 0.05) (type solid)) (fill no) (layer "F.CrtYd"))')
    L.append(f'\t(fp_text user "${{REFERENCE}}" (at 0 0 0) (layer "F.Fab") (effects (font (size {min(1,bx/5):.2f} {min(1,bx/5):.2f}) (thickness {min(0.15,bx/33):.2f}))))')
    for (n,x,y,w,h) in pads:
        L.append(f'\t(pad "{n}" smd roundrect (at {r2(x)} {r2(y)}) (size {r2(w)} {r2(h)}) (layers "F.Cu" "F.Paste" "F.Mask") (roundrect_rratio 0.25))')
    for (x,y,d) in holes:
        L.append(f'\t(pad "" np_thru_hole circle (at {r2(x)} {r2(y)}) (size {d} {d}) (drill {d}) (layers "*.Cu" "*.Mask"))')
    if model:
        L.append(f'\t(model "${{KIPRJMOD}}/lib_ff/pdap_ff.3dshapes/{name}.step" (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 0)))')
    L.append(')')
    open(os.path.join(OUT,name+'.kicad_mod'),'w').write('\n'.join(L)+'\n')

def ind2(name,descr,tags,body,gap,pw,pl,model=True):
    c=gap/2+pw/2
    fp(name,descr,tags,body,[('1',-c,0,pw,pl),('2',c,0,pw,pl)],model=model)

# L2 Coilcraft XEL4030 doc 1321-5 (11/02/18): body 4.0x4.0, land 0.98 x 3.4, inner gap 2.37; -102 height 3.10 max
ind2('L_Coilcraft_XEL4030','Coilcraft XEL4030 shielded power inductor 4.0x4.0x3.1mm max (-102), Coilcraft recommended land pattern (Doc 1321-5): pads 0.98x3.40, gap 2.37',
     'inductor coilcraft xel xel4030 smd',(4.0,4.0),2.37,0.98,3.4)
# L32 Changjiang FNR4030S: A=B=4.0, C 3.0 max; land a=1.9 b=1.1 c=3.7 (typ)
ind2('L_Changjiang_FNR4030S','Changjiang (CJiang) FNR4030S shielded power inductor 4.0x4.0x3.0mm max, datasheet recommended land a=1.9 b=1.1 c=3.7 (LCSC C167883)',
     'inductor cjiang fnr4030s smd',(4.0,4.0),1.9,1.1,3.7,model=False)
# L5/L6 Sunlord WPN4020H: 4.0x4.0x2.0 max; land a=1.9 b=1.1 c=3.7
ind2('L_Sunlord_WPN4020H','Sunlord WPN4020H wire wound power inductor 4.0x4.0x2.0mm max, Sunlord recommended land a=1.9 b=1.1 c=3.7 (Revised 2021/08/16), LCSC C98363',
     'inductor sunlord wpn4020 smd',(4.0,4.0),1.9,1.1,3.7)
# SW1 ShouHan MSS22C02G2-KC: body 7.15x3.55, 6 pads 0.8x1.1 pitch 2.5, rows inner 4.5 outer 6.7, 2x NPTH 0.9 at 3.0 spacing
pads=[]
for i,x in enumerate((-2.5,0,2.5)):
    pads.append((str(i+1),x,-2.8,0.8,1.1)); pads.append((str(i+4),x,2.8,0.8,1.1))
fp('SW_Slide_ShouHan_MSS22C02','ShouHan MSS22C02G2-KC slide switch, 2 position, 6 pin SMD, body 7.15x3.55x1.5mm, actuator 2.0mm, datasheet land pattern (spec 2nd ed. 2020-06-17), LCSC C2858291',
   'switch slide spdt smd shouhan mss22c02',(7.15,3.55),sorted(pads),holes=[(-1.5,0,0.9),(1.5,0,0.9)],cy_clear=0.5,pin1=(-3.2,-2.3,-3.2,-3.3))
print('ok')

# SW2-SW6 dome: EE Bot design default (NOT an HYP spec - HYP 600-415S drawing gives no PCB pad/vent).
# Pad 1 centre Ø1.6; pad 2 ring ID 2.2 / OD 4.6 (0.3 gap). Mask open, no paste, no vent. Dome Ø4.0 (HYP 600-4xx).
def dome():
    n='SW_Dome_4mm_Ring'
    d=('Metal dome switch 4mm (HYP 600-415S, dome D=4.0mm) PCB pad. EE Bot design default, NOT an HYP spec (HYP gives no land pattern): '
       'pad 1 centre dia 1.6mm, pad 2 (GND) ring ID 2.2 OD 4.6mm, 0.3mm gap, mask open, no paste, no vent')
    rc=(1.1+2.3)/2; rw=2.3-1.1; cy=ceil01(2.3+0.5)
    L=[f'(footprint "{n}"','\t(version 20240108)','\t(generator "pdap_ff_build")','\t(generator_version "1.0")','\t(layer "F.Cu")',
       f'\t(descr "{d}")','\t(tags "switch dome metal snap 4mm ring")','\t(attr smd)',
       f'\t(property "Reference" "REF**" (at 0 {-cy-0.8} 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
       f'\t(property "Value" "{n}" (at 0 {cy+0.8} 0) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))',
       '\t(property "Footprint" "" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))',
       '\t(property "Datasheet" "" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))',
       f'\t(property "Description" "{d}" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))',
       '\t(fp_circle (center 0 0) (end 2.6 0) (stroke (width 0.12) (type solid)) (fill no) (layer "F.SilkS"))',
       '\t(fp_circle (center 0 0) (end 2.0 0) (stroke (width 0.1) (type solid)) (fill no) (layer "F.Fab"))',
       f'\t(fp_circle (center 0 0) (end {cy} 0) (stroke (width 0.05) (type solid)) (fill no) (layer "F.CrtYd"))',
       '\t(fp_text user "${REFERENCE}" (at 0 0 0) (layer "F.Fab") (effects (font (size 0.6 0.6) (thickness 0.09))))',
       '\t(pad "1" smd circle (at 0 0) (size 1.6 1.6) (layers "F.Cu" "F.Mask"))',
       f'\t(pad "2" smd custom (at {rc} 0) (size 0.6 0.6) (layers "F.Cu" "F.Mask") (options (clearance outline) (anchor circle))'
       f' (primitives (gr_circle (center {-rc} 0) (end {r2(-rc+rc)} 0) (width {r2(rw)}) (fill no))))',
       ')']
    open(os.path.join(OUT,n+'.kicad_mod'),'w').write('\n'.join(L)+'\n')
dome(); print('dome ok')

# J1 Shou Han TYPE-C 16PIN 2MD(073), LCSC C2765186. Drawing: Shou Han spec, page 1 "RECOMMENDED PCB LAYOUT", rev A.
# Frame: rear shell slot centre y=+1.075 (same frame as stock GCT USB4105). Datasheet y offsets above rear slot:
# pads 4.17..5.32 (len 1.15), front slot 4.18, NPTH 3.68. DERIVED (scaled from drawing, approved): slot copper width 1.0,
# PCB edge 2.6 past rear-slot centre.
def usbc():
    n='USB_C_Receptacle_ShouHan_TYPE-C-16PIN-2MD-073'
    yr=1.075; yp=r2(yr-(4.17+5.32)/2); yf=r2(yr-4.18); yh=r2(yr-3.68); ye=r2(yr+2.6)
    d=('USB 2.0 Type-C receptacle, Shou Han TYPE-C 16PIN 2MD(073), LCSC C2765186, 16P, top mount, horizontal. Land per Shou Han drawing rev A '
       '(pads 0.6/0.3 x 1.15, pitch 0.5, NPTH 0.65 at 5.78, slots drill 0.6x1.7 / 0.6x1.4 at 8.64). '
       'DERIVED (scaled from drawing, not dimensioned): shell slot copper width 1.0mm; PCB edge 2.6mm past rear-slot centre. '
       'Hole-to-pad clearance ~0.165mm is inherent to the vendor layout')
    cx=r2(4.32+0.5+0.5); ytop=r2(yp-1.15/2-0.5); ybot=r2(ye+0.5)
    L=[f'(footprint "{n}"','\t(version 20240108)','\t(generator "pdap_ff_build")','\t(generator_version "1.0")','\t(layer "F.Cu")',
       f'\t(descr "{d}")','\t(tags "USB C Type-C receptacle USB2.0 16P ShouHan 2MD073")','\t(attr smd)',
       f'\t(property "Reference" "REF**" (at 0 {r2(ytop-1)} 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
       f'\t(property "Value" "{n}" (at 0 {r2(ybot+1)} 0) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))',
       '\t(property "Footprint" "" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))',
       '\t(property "Datasheet" "https://datasheet.lcsc.com/datasheet/pdf/2d53d8d8199c9dd6666d9bc9ac7c3a1e.pdf?productCode=C2765186" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))',
       f'\t(property "Description" "{d}" (at 0 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1.27 1.27))))']
    sl=lambda a,b,c,e,lay,w: L.append(f'\t(fp_line (start {a} {b}) (end {c} {e}) (stroke (width {w}) (type solid)) (layer "{lay}"))')
    for s in (-1,1):
        sl(s*4.58,-1.8,s*4.58,-0.1,'F.SilkS',0.12)           # between slot copper (>=0.25 clear)
    L.append(f'\t(fp_rect (start -4.47 {r2(ye-7.35)}) (end 4.47 {ye}) (stroke (width 0.1) (type solid)) (fill no) (layer "F.Fab"))')
    sl(-cx,ye,cx,ye,'Dwgs.User',0.1)
    L.append(f'\t(fp_text user "PCB Edge (derived)" (at 0 {r2(ye-0.6)} 0) (layer "Dwgs.User") (effects (font (size 0.5 0.5) (thickness 0.08))))')
    L.append(f'\t(fp_rect (start {-cx} {ytop}) (end {cx} {ybot}) (stroke (width 0.05) (type solid)) (fill no) (layer "F.CrtYd"))')
    L.append('\t(fp_text user "${REFERENCE}" (at 0 0 0) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))')
    for x in (-2.89,2.89):
        L.append(f'\t(pad "" np_thru_hole circle (at {x} {yh}) (size 0.65 0.65) (drill 0.65) (layers "*.Cu" "*.Mask"))')
    pins=[('A1',-3.2,.6),('A4',-2.4,.6),('A5',-1.25,.3),('A6',-.25,.3),('A7',.25,.3),('A8',1.25,.3),('A9',2.4,.6),('A12',3.2,.6),
          ('B1',3.2,.6),('B4',2.4,.6),('B5',1.75,.3),('B6',.75,.3),('B7',-.75,.3),('B8',-1.75,.3),('B9',-2.4,.6),('B12',-3.2,.6)]
    for p,x,w in pins:
        L.append(f'\t(pad "{p}" smd roundrect (at {x} {yp}) (size {w} 1.15) (layers "F.Cu" "F.Paste" "F.Mask") (roundrect_rratio 0.25))')
    for x in (-4.32,4.32):
        L.append(f'\t(pad "S1" thru_hole oval (at {x} {yf}) (size 1 2.1) (drill oval 0.6 1.7) (layers "*.Cu" "*.Mask"))')
        L.append(f'\t(pad "S1" thru_hole oval (at {x} {yr}) (size 1 1.8) (drill oval 0.6 1.4) (layers "*.Cu" "*.Mask"))')
    L.append(')')
    open(os.path.join(OUT,n+'.kicad_mod'),'w').write('\n'.join(L)+'\n')
usbc(); print('usbc ok')
