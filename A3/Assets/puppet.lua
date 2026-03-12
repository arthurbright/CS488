rootNode = gr.node('root')
green = gr.material({0.333, 0.667, 0}, {0.1, 0.1, 0.0}, 10)
shiny_white = gr.material({0.99, 0.99, 0.99}, {1.0, 1.0, 1.0}, 2)
white = gr.material({0.99, 0.99, 0.99}, {0.0, 0.0, 0.0}, 1)
blue = gr.material({0.2, 0.2, 0.8}, {0.8, 0.8, 0.8}, 50.0)
black = gr.material({0.1, 0.1, 0.1}, {0.8, 0.8, 0.8}, 50.0)
shiny_black = gr.material({0.1, 0.1, 0.1}, {0.5, 0.5, 0.5}, 10)
orange = gr.material({0.988, 0.502, 0.125}, {0.988, 0.502, 0.125}, 50.0)
boot_orange = gr.material({0.988, 0.502, 0.125}, {0.4, 0.1, 0.1}, 50.0)
yellow = gr.material({235/255, 175/255, 6/255}, {0.1, 0.1, 0.1}, 50.0)
red = gr.material({179/255, 54/255, 24/255}, {0.9, 0.6, 0.6}, 5)


-- skeleton
neck = gr.joint('neck joint', {-45, 0, 45}, {-0, 0, 0})
neck:translate(0.0, 0.3521 * 2, 0.0597 * 2)
rootNode:add_child(neck)

head_pivot = gr.joint('head pivot', {0, 0, 0}, {-90, 0, 90})
head_pivot:translate(0.0, 0.788 * 2, 0)
neck:add_child(head_pivot)

head_nod = gr.joint('head nod', {-30, 0, 30}, {0, 0, 0})
head_pivot:add_child(head_nod)


head = gr.node('head')
head:translate(0.0, 0, 0.1169 * 2)
head_nod:add_child(head)


tail1 = gr.joint('tail1', {0, 0, 0}, {-30, 0, 30})
tail1:translate(0.0, -1.077 * 2, -0.603 * 2)
rootNode:add_child(tail1)

tail2 = gr.joint('tail2', {0, 0, 0}, {-30, 0, 30})
tail2:translate(0.0, 0.0, -0.4178 * 2)
tail1:add_child(tail2)

tail3 = gr.joint('tail3', {0, 0, 0}, {-30, 0, 30})
tail3:translate(0.0, 0.0, -(0.679 - 0.4178) * 2)
tail2:add_child(tail3)

-- arms/legs (symmetry)
for x = -1, 1, 2 do

    shoulder = gr.joint('shoulder', {-40, 0, 40}, {x * 90, x * 90, x * 90})
    shoulder:translate(x * 0.3419 * 2, 0.2774 * 2, 0.0045 * 2)
    rootNode:add_child(shoulder)

    elbow = gr.joint('elbow', {0, 0, 0}, {math.min(-100 * x, 0), 0, math.max(0, -10 0 * x)})
    elbow:translate(0, 0, 0.4775 * 2)
    shoulder:add_child(elbow)

    wrist = gr.joint('wrist', {-45, 0, 45}, {0, 0, 0})
    wrist:translate(0, 0, 0.3730 * 2)
    elbow:add_child(wrist)

    -- GEO
    a = gr.mesh('sphere', 'shoulder mesh')
    a:scale(0.31, 0.31, 0.31)
    a:set_material(green)
    shoulder:add_child(a)

    a = gr.mesh('sphere', 'up arm')
    a:scale(1.13 * 0.2972, 1.28 * 0.295, 1.16 * 0.4997)
    a:translate(0, 0, 0.2235 * 2)
    a:set_material(green)
    shoulder:add_child(a)

    a = gr.mesh('sphere', 'elbow mesh')
    a:scale(0.26, 0.26, 0.26)
    a:set_material(green)
    elbow:add_child(a)

    a = gr.mesh('sphere', 'low arm')
    a:scale(1.13 * 0.2372, 1.28 * 0.2450, 1.16 * 0.4442)
    a:translate(0, 0, 0.227 * 2)
    a:set_material(green)
    elbow:add_child(a)

    a = gr.mesh('sphere', 'wrist')
    a:scale(1.22 * 0.3348, 1.45 * 0.1226, 1.53 * 0.2755)
    a:translate(x * -0.0384 * 2, 0.0119 * 2, 0.1827 * 2)
    a:set_material(green)
    wrist:add_child(a)

    a = gr.mesh('sphere', 'thumb')
    a:scale(1.31 * 0.1121,1.60 * 0.1111, 1.53 * 0.3303)
    a:rotate('y', x * -38)
    a:rotate('z', x * 27.19)
    a:rotate('x', 6.07)
    a:translate(x * -0.232 * 2, -0.0639 * 2, 0.2176 * 2)
    a:set_material(green)
    wrist:add_child(a)

    a = gr.mesh('sphere', 'index')
    a:scale(1.3 * 0.1121, 1.44 * 0.1111, 1.65 * 0.2987)
    a:rotate('y', x * -7.37)
    a:rotate('z', -10.2)
    a:translate(x * -0.152 * 2, -0.0038 * 2, 0.4228 * 2)
    a:set_material(green)
    wrist:add_child(a)

    a = gr.mesh('sphere', 'middle')
    a:scale(1.23 * 0.1121, 1.43 * 0.1111, 1.76 * 0.3305)
    a:rotate('y', x * 6.11)
    a:rotate('z', -8.76)
    a:translate(x * 0.0203 * 2, -0.0039 * 2, 0.459 * 2)
    a:set_material(green)
    wrist:add_child(a)

    a = gr.mesh('sphere', 'ring')
    a:scale(1.31 * 0.1121, 1.38 * 0.1111, 1.73 * 0.2749)
    a:rotate('y', x * 18.24)
    a:rotate('z', -8.73)
    a:translate(x * 0.1769 * 2, -0.0096 * 2, 0.4169 * 2)
    a:set_material(green)
    wrist:add_child(a)

    --------- LEG START
    hip = gr.joint('hip', {-45, -20, 45}, {0, 0, 0})
    hip:translate(x * 0.43 * 2, -1.03 * 2, -0.21 * 2)
    rootNode:add_child(hip)

    knee = gr.joint('knee', {0, 20, 90}, {0, 0, 0})
    knee:translate(x * 0.021 * 2, -0.455 * 2, -0.0154 * 2)
    hip:add_child(knee)

    ankle = gr.joint('ankle', {-20, 0, 25}, {0, 0, 0})
    ankle:translate(x * 0 * 2, -0.421 * 2, -0 * 2)
    knee:add_child(ankle)

    -- meshes
    a = gr.mesh('sphere', 'thigh')
    a:scale(0.7033, 1.0380, 0.6841)
    a:translate(0, -0.135 * 2, 0)
    a:set_material(green)
    hip:add_child(a)

    a = gr.mesh('sphere', 'calf')
    a:scale(0.4790, 0.7, 0.4696)
    a:translate(0, -0.08 * 2, 0)
    a:set_material(green)
    knee:add_child(a)

    a = gr.mesh('sphere', 'rim')
    a:scale(0.6459, 0.2486, 0.6529)
    a:translate(0, 0.1458 * 2, 0)
    a:set_material(boot_orange)
    ankle:add_child(a)

    a = gr.mesh('sphere', 'toes')
    a:scale(0.6473, 0.6877, 0.7769)
    a:translate(-0.0381 * 2, -0.264 * 2, 0.5746 * 2)
    a:set_material(boot_orange)
    ankle:add_child(a)

    a = gr.mesh('sphere', 'heel')
    a:scale(0.615, 0.8625, 0.7769)
    a:translate(-0.0133 * 2, -0.1711 * 2, -0.01 * 2)
    a:set_material(boot_orange)
    ankle:add_child(a)

    a = gr.mesh('sphere', 'foot middle')
    a:scale(0.6347, 0.6357, 0.7769)
    a:translate(-0.0133 * 2, -0.262 * 2, 0.2416 * 2)
    a:set_material(boot_orange)
    ankle:add_child(a)

    a = gr.mesh('sphere', 'sole')
    a:scale(0.5467, 0.2287, 1.1)
    a:translate(-0.0321 * 2, -0.526 * 2, 0.2947 * 2)
    a:set_material(yellow)
    ankle:add_child(a)

end

-- Geometry

-- TAIL
t = gr.mesh('sphere', 't1')
t:set_material(green)
tail1:add_child(t)
t = gr.mesh('sphere', 't2')
t:scale(0.7, 0.7, 0.7)
t:set_material(green)
tail2:add_child(t)
t = gr.mesh('sphere', 't3')
t:scale(0.43, 0.43, 0.43)
t:set_material(green)
tail3:add_child(t)
t = gr.mesh('sphere', 't4')
t:scale(0.15, 0.15, 0.15 * 2.696)
t:translate(0, 0, -0.2)
t:set_material(green)
tail3:add_child(t)


--- TORSO
torso_1 = gr.mesh('sphere', 'torso')
torso_1:set_material(green)
rootNode:add_child(torso_1)

torso_2 = gr.mesh('sphere', 'torso')
torso_2:scale(1.43, 1.67, 1.43)
torso_2:rotate('x', 19.71)
torso_2:translate(0, -0.779 * 2, -0.104 * 2)
torso_2:set_material(green)
rootNode:add_child(torso_2)

torso_2 = gr.mesh('sphere', 'torso3')
torso_2:scale(1.2, 1.2, 1.2)
torso_2:translate(0, -0.3107 * 2, -0.0061 * 2)
torso_2:set_material(green)
rootNode:add_child(torso_2)

belly = gr.mesh('sphere', 'belly')
belly:scale(1.2, 1.731, 0.8353)
belly:rotate('x', 5.71)
belly:translate(0, -0.604 * 2, 0.2521 * 2)
belly:set_material(white)
rootNode:add_child(belly)

belly = gr.mesh('sphere', 'belly')
belly:scale(0.9192, 1, 0.9592)
belly:translate(0, -0.0065 * 2, 0.0714 * 2)
belly:set_material(white)
rootNode:add_child(belly)

shell = gr.mesh('sphere', 'shell')
shell:scale(0.87, 0.87, 0.87)
shell:translate(0, -0.145 * 2, -0.4178 * 2)
shell:set_material(red)
rootNode:add_child(shell)

shell = gr.mesh('sphere', 'shell')
shell:scale(0.81 * 1.223, 0.87 * 0.4184, 0.87 * 1.083)
shell:rotate('x', -50.5)
shell:translate(0, -0.155 * 2, -0.453 * 2)
shell:set_material(white)
rootNode:add_child(shell)

shell = gr.mesh('sphere', 'shell')
shell:scale(0.81 * 1.223, 0.87 * 0.4184, 0.87 * 1)
shell:rotate('x', -71.57)
shell:translate(0, -0.055 * 2, -0.409 * 2)
shell:set_material(white)
rootNode:add_child(shell)

-- NECK
neck_M = gr.mesh('sphere', 'neckm')
neck_M:scale(0.60, 1, 0.54 * 0.95)
neck_M:set_material(green)
neck:add_child(neck_M)


-- HEAD
head_M = gr.mesh('sphere', 'headmain')
head_M:scale(1.06, 1.06 * 1.15, 1.06 * 1.14)
head_M:set_material(green)
head:add_child(head_M)

h = gr.mesh('sphere', 'headback')
h:scale(0.5697, 1, 0.416)
h:translate(0, 0.4761*2, -0.264*2)
h:set_material(green)
head:add_child(h)

-- spines
h = gr.mesh('sphere', 'spine')
h:scale(0.3004, 0.4588, 0.6062)
h:rotate('x', 17.07)
h:translate(0, 0.4533*2, -0.4510*2)
h:set_material(orange)
head:add_child(h)
h = gr.mesh('sphere', 'spine')
h:scale(0.3004, 0.4588, 0.6062)
h:rotate('x', 5.3)
h:translate(0, -0.0185*2, -0.654*2)
h:set_material(orange)
head:add_child(h)
h = gr.mesh('sphere', 'spine')
h:scale(0.3004, 0.4588, 0.6062)
h:rotate('x', -30.9)
h:translate(0, -0.448*2, -0.507*2)
h:set_material(orange)
head:add_child(h)


h = gr.mesh('sphere', 'nose')
h:scale(1.41, 1.41, 1.41)
h:translate(0, 0.1309*2, 0.7085*2)
h:set_material(green)
head:add_child(h)

h = gr.mesh('sphere', 'mouth')
h:scale(0.66, 0.66 * 0.3705, 0.66 * 0.8391)
h:translate(0, -0.526*2, 0.2106*2)
h:set_material(white)
head:add_child(h)

h = gr.mesh('sphere', 'nape')
h:scale(1.06, 1.06 * 1.057, 1.06)
h:translate(0, -0.1137*2, -0.1775*2)
h:set_material(green)
head:add_child(h)

h = gr.mesh('sphere', 'subcheek')
h:scale(1.06, 1.06 * 0.9176, 1.06 * 0.9698)
h:translate(0, -0.1879*2, -0.041*2)
h:set_material(white)
head:add_child(h)


-- symmetry over x
for x = -1, 1, 2 do
    h = gr.mesh('sphere', 'eye cover')
    h:scale(1.09 * 0.6365, 1, 0.4575)
    h:translate(0.186*2 * x, 0.7572*2, -0.0972*2)
    h:set_material(green)
    head:add_child(h)

    h = gr.mesh('sphere', 'eye white')
    h:scale(0.5866, 0.8658, 0.4575)
    h:translate(0.1749*2 * x, 0.7382*2, -0.0541*2)
    h:set_material(shiny_white)
    head:add_child(h)

    h = gr.mesh('sphere', 'eye blue')
    h:scale(0.3047, 0.4880, 0.2693)
    h:translate(0.1907*2 * x, 0.7340*2, 0.0586*2)
    h:set_material(blue)
    head:add_child(h)

    h = gr.mesh('sphere', 'eye black')
    h:scale(0.2712, 0.4459, 0.2762)
    h:translate(0.1929*2 * x, 0.7341*2, 0.0629*2)
    h:set_material(shiny_black)
    head:add_child(h)

    h = gr.mesh('sphere', 'nostril')
    h:scale(0.1, 0.1, 0.1)
    h:translate(0.0805*2 * x, 0.6416*2, 1.128*2)
    h:set_material(black)
    head:add_child(h)

    h = gr.mesh('sphere', 'cheek')
    h:scale(0.86 * 0.95, 0.86, 0.86)
    h:translate(0.2282*2 * x, -0.162*2, -0.202*2)
    h:set_material(white)
    head:add_child(h)

end

h = gr.mesh('sphere', 'eye shine')
h:scale(0.0463, 0.0777, 0.0550)
h:translate(0.2352*2, 0.7921*2, 0.1692*2)
h:set_material(shiny_white)
head:add_child(h)
h = gr.mesh('sphere', 'eye shine')
h:scale(0.0463, 0.0777, 0.0550)
h:translate(-0.1678*2, 0.7921*2, 0.1692*2)
h:set_material(shiny_white)
head:add_child(h)
-- h = gr.mesh('sphere', '')
-- h:scale(1.09 * 0.6365, 1, 0.4575)
-- h:translate(0.186*2, 0.7572*2, -0.0972*2)
-- h:set_material(green)
-- head:add_child(h)


-- Return the root with all of it's childern.  The SceneNode A3::m_rootNode will be set
-- equal to the return value from this Lua script.
return rootNode
