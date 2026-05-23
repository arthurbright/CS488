
white = gr.material({0.8, 0.8, 0.8}, {1, 1, 1}, 50)



gold = gr.material({0.5, 0.5, 0.8}, {1, 1, 1}, 5, 0.1, 1, 1.125) -- blue

negative = gr.material({0, 0, 0}, {0, 0, 0}, 1)

-- gold = gr.material({1.0, 1.0, 1.0}, {0.8, 0.8, 0.8}, 3)
grass = gr.material({0.1, 0.7, 0.1}, {0.0, 0.0, 0.0}, 0)
blue = gr.material({1.0, 1.0, 1}, {1.0, 1.0, 1.0}, 5, 0.1, 4, 1.125) -- transparent
red = gr.material({1.0, 0, 0}, {1.0, 1.0, 1.0}, 5) -- transparent

-- 196, 150, 114
-- 242, 137, 102
disk_color = gr.material({242.0/255, 137.0/255, 102.0/255}, {1.0, 1.0, 1.0}, 50)
cyan = gr.material({0, 1.0, 0.8}, {0.8, 0.8, 0.8}, 3, 0.1, 1.0, 1.08)

metallic = gr.material({1.0, 0.1, 0.65}, {0.8, 0.8, 0.8}, 25, 0.6)
mirror = gr.material({1.0, 1.0, 1.0}, {0.8, 0.8, 0.8}, 25, 0.8)

polished = gr.material({95.0/255, 232.0/255, 237.0/255}, {0.8, 0.8, 0.8}, 25, 0.3)

-- platform_color = gr.material({135.0/255, 83.0/255, 66.0/255}, {0.5, 0.5, 0.5}, 25)
platform_color = disk_color
other_ball_color = gr.material({1.0, 0.5, 0.5}, {0.8, 0.8, 0.8}, 3, 0.02, 0.7, 1.07)


---------------------------------------------------
scene = gr.node('scene')

LENGTH = 6
pendulum_pos = gr.node('pendulum_pos')
scene:add_child(pendulum_pos)
pendulum_pos:translate(0, LENGTH, 0)

pendulum = gr.node('pendulum')
pendulum_pos:add_child(pendulum)
pendulum:rotate('z', 45)


c = gr.cube('string')
pendulum:add_child(c)
c:set_material(white)
c:translate(-0.5, -0.5, -0.5)
c:scale(0.05, (LENGTH - 1), 0.05)
c:translate(0, -LENGTH/2 + 0.5, 0)

pendulum_end = gr.node('pend')
pendulum_end:translate(0, -LENGTH, 0)
pendulum:add_child(pendulum_end)


--- main ball
ball_pos = gr.node('ball_pos')
pendulum_end:add_child(ball_pos)

ball = gr.sphere('Ball')
ball_pos:add_child(ball)
ball:set_material(cyan)

-- ball = gr.cube('debugball')
-- ball:set_material(grass)
-- ball:translate(0, 4, 0)
-- scene:add_child(ball)


-- disk
RAD = 6
disk_pos = gr.node('disk_pos')
scene:add_child(disk_pos)
disk_pos:translate(0, -RAD + 2, 0)

disk = gr.sphere('Bdisk')
disk_pos:add_child(disk)
disk:set_material(disk_color)
disk:scale(RAD, RAD, RAD)
disk:rotate('x', 92)

disk_neg = gr.cube('Bdisk')
disk:add_child(disk_neg)
disk_neg:translate(-0.5, -0.5, -0.5)
disk_neg:set_material(negative)
disk_neg:scale(2, 2, 2)
disk_neg:translate(1.02, 0, 0)

disk_neg = gr.cube('Bdisk')
disk:add_child(disk_neg)
disk_neg:translate(-0.5, -0.5, -0.5)
disk_neg:set_material(negative)
disk_neg:scale(2, 2, 2)
disk_neg:translate(-1.02, 0, 0)

-- circular hole
disk_neg = gr.sphere('Bdisk')
disk:add_child(disk_neg)
disk_neg:set_material(negative)
disk_neg:scale(6/RAD, 1/RAD, 1/RAD)
disk_neg:translate(0, 4/RAD, 0)

-- line hole
disk_neg = gr.sphere('Bdisk')
disk:add_child(disk_neg)
disk_neg:set_material(negative)
disk_neg:scale(6/RAD, 2/RAD, 0.2/RAD)
disk_neg:translate(0, 5/RAD, 0)

-- circular hole
disk_neg = gr.sphere('Bdisk')
disk:add_child(disk_neg)
disk_neg:set_material(negative)
disk_neg:scale(6/RAD, 1/RAD, 1/RAD)
disk_neg:translate(0, -4/RAD, 0)

-- line hole
disk_neg = gr.sphere('Bdisk')
disk:add_child(disk_neg)
disk_neg:set_material(negative)
disk_neg:scale(6/RAD, 2/RAD, 0.2/RAD)
disk_neg:translate(0, -5/RAD, 0)


-------------------------------------
-- bounce pad
bounce = gr.cube('bounce')
scene:add_child(bounce)
bounce:translate(-0.5, -0.5, -0.5)
bounce:scale(3.0, 1.0, 3.0);
bounce:rotate('z', -10)
bounce:translate(4.2429 - 0.2, -10.4298 - 0.8, 0.0)
bounce:set_material(metallic)


landing_n = gr.sphere('Blanding')
scene:add_child(landing_n)
landing_n:scale(4, 4, 4)
landing_n:translate(12.793, 0.5625 - 2 - 1 - 6, 0.0)
landing_n:set_material(negative)

-- landing
landing = gr.sphere('Blanding')
scene:add_child(landing)
landing:scale(1, 2, 1)
landing:translate(12.793, 0.5625 - 2 - 1, 0.0)
landing:set_material(platform_color)



ball2 = gr.sphere('ball2')
scene:add_child(ball2)
ball2:translate(12.793 + 2, 0.5625, 0.0)
ball2:set_material(other_ball_color)



p = gr.sphere('ball3')
scene:add_child(p)
p:scale(1.01, 1.01, 1.01)
p:translate(12.793405, 0.5625, 0)
p:set_material(polished)


polisher_pos = gr.node('polisher_pos')
scene:add_child(polisher_pos)
polisher_pos:translate(12.793, 0.5625 + 2, 0.0)

polisher = gr.cube('polisher')
polisher_pos:add_child(polisher)
polisher:translate(-0.5, -0.5, -0.5)
polisher:scale(0.0002, 0.1, 0.0002)
polisher:set_material(polished)

-- negatives
p = gr.cube('Ball')
polisher_pos:add_child(p)
p:translate(-0.5, -0.5, -0.5)
p:scale(4, 4, 4)
p:translate(0, 2.11, 0)
p:set_material(negative)



--------------- polished ball

p = gr.cube('ball3')
polisher_pos:add_child(p)
p:translate(-0.5, -0.5, -0.5)
p:scale(4, 4, 4)
p:translate(0, -2.11, 0)
p:set_material(negative)



-- second polisher
-- polisher2_pos = gr.node('polisher2_pos')
-- scene:add_child(polisher2_pos)
-- polisher2_pos:translate(12.9, 0.874986, 2.5)

-- polisher2 = gr.cube('polisher2')
-- polisher2_pos:add_child(polisher2)
-- polisher2:translate(-0.5, -0.5, -0.5)
-- polisher2:scale(0.0002, 0.1, 0.0002)
-- polisher2:set_material(grass)


-- home

home = gr.sphere('home')
scene:add_child(home)
home:translate(12.793405, -8.4219 - 0.3, 0)
home:set_material(negative)

home2 = gr.cube('home')
home:add_child(home2)
home2:translate(-0.5, -0.5, -0.5)
home2:scale(10, 1, 10)
home2:translate(0, -0.5, 0)
home2:set_material(disk_color)
yellow = gr.material({1.0, 1.0, 1.0}, {0.8, 0.8, 0.8}, 3, 0.1, 0.5, 1.1)

home3 = gr.cube('h')
home:add_child(home3)
home3:rotate('y', 45)
home3:translate(2, 0.25, -2.5)
home3:set_material(yellow)


home3 = gr.sphere('h')
home:add_child(home3)
-- home3:rotate('y', 60)
home3:translate(-2, 1, 2.5)
home3:set_material(mirror)


-- The lights
l1 = gr.light({200,200,200}, {0.8, 0.8, 0.8}, {1, 0, 0})
l2 = gr.light({0, 5, 20}, {0.4, 0.4, 0.8}, {1, 0, 0})

-- 12.793405, 0.5625, 0)
dim = 128
gr.render(scene, 'anim_dummy.png', dim, dim,
	  {10, 7.5, 13}, 
	-- {10 + 12.8, 7.5 + 0.56, 13},
	  {0, 0, 0},
	-- {12.793405, 0.5625, 0},
	  {0, 1, 0}, 35,
	  {0.4, 0.4, 0.4}, {l1})
