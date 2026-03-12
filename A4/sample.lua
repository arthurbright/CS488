-- test for hierarchical ray-tracers.
-- Thomas Pflaum 1996


red = gr.material({1.0, 0.5, 0.5}, {0.8, 0.8, 0.8}, 3, 0.02, 0.7, 1.07)
cyan = gr.material({0, 1.0, 0.8}, {0.8, 0.8, 0.8}, 3, 0.1, 1.0, 1.08)
transparent = gr.material({1.0, 1.0, 1.0}, {0.8, 0.8, 0.8}, 3, 0.1, 1.0, 1.07)

metallic = gr.material({1.0, 0.1, 0.65}, {0.8, 0.8, 0.8}, 25, 0.6)

mirror = gr.material({1.0, 0.7, 1.0}, {0.8, 0.8, 0.8}, 25, 0.8)

yellow = gr.material({1.0, 1.0, 0.2}, {0.8, 0.8, 0.8}, 3, 0.1, 0.5, 1.1)

deepblue = gr.material({0.0, 0.0, 0.4}, {0.8, 0.8, 0.8}, 0.3)


-- gold = gr.material({1.0, 1.0, 1.0}, {0.8, 0.8, 0.8}, 3)
grass = gr.material({0.3, 0.7, 0.2}, {0.0, 0.0, 0.0}, 25, 0.2, 0.5, 1.1)
blue = gr.material({0.4, 0.6, 1}, {0.5, 0.4, 0.8}, 25)

scene = gr.node('scene')
-- scene:translate(0, -2, -15)

--- balls
s = gr.nh_sphere('s', {0, 1, 1.4}, 1)
scene:add_child(s)
s:set_material(transparent)
-- -- s:scale(2.0, 1.0, 1.0);
-- s:translate(0, 1, 1)

s = gr.sphere('s')
scene:add_child(s)
s:set_material(cyan)
s:translate(-3, 1, 1)

s = gr.sphere('s')
scene:add_child(s)
s:set_material(red)
s:translate(3, 1, 1)

-- CHECKERBOARD FLOOR
-- materials
white = gr.material({1,1,1}, {0.3,0.3,0.3}, 100)
black = gr.material({0.2,0.2,0.2}, {0.3,0.3,0.3}, 100)

board_size = 8
board_scale = 1

checkerboard = gr.node('checker')
scene:add_child(checkerboard) 
checkerboard:scale(board_scale, board_scale, board_scale)


plane = gr.mesh( 'plane', 'plane.obj' ) 
checkerboard:add_child(plane) 
plane:set_material(black) 
plane:translate(0, -0.001, 0)
plane:scale(board_size, board_size, board_size)

for i = 0, board_size - 1 do
  for j = 0, board_size - 1 do
	if (i + j) % 2 == 0 then

		tile = gr.mesh('tile' .. i .. '_' .. j, 'plane.obj')
		checkerboard:add_child(tile)
		tile:set_material(white)

		tile:translate(i * 2 - board_size + 1, 0, j * 2 - board_size + 1)
    end
  end
end

-- background
background = gr.node('bg')
scene:add_child(background)
background:translate(0, 0, -4)

c = gr.cube('c')
background:add_child(c)
c:set_material(blue)
c:scale(3, 3, 3)
c:rotate('Y', 30)
c:translate(0.5, 0, 0)

-- b = gr.sphere( 'b') 
-- background:add_child(b) 
-- b:set_material(deepblue) 
-- -- b:scale(2, 2, 2)
-- b:rotate('Y', 30)
-- b:translate(1.5, 4, 0)

c = gr.cube('c')
background:add_child(c)
c:set_material(grass)
c:scale(1, 4, 1)
c:rotate('Y', -45)
c:translate(0.3, 0, 0.5)


c = gr.nh_box('b', {4.3, 0, 5.5}, 1)
background:add_child(c)
c:set_material(yellow)
-- c:scale(1, 4, 1)
c:rotate('Y', -45)

s = gr.sphere('s')
background:add_child(s)
s:set_material(mirror)
s:scale(2.5, 2.5, 2.5)
s:translate(-3, 2.5, 0)

-- buckyball
b = gr.mesh( 'b', 'buckyball.obj' ) 
background:add_child(b) 
b:set_material(metallic) 
b:scale(0.3, 0.3, 0.3)
b:translate(1.3, 0.2, 8)


-- The lights
l1 = gr.light({200,200,-200}, {0.8, 0.8, 0.8}, {1, 0, 0})
l2 = gr.light({200, 400, 200}, {0.8, 0.8, 0.8}, {1, 0, 0})

dim = 1024
gr.render(scene, '../sample2.png', dim, dim,  -- TODO: make 512
	  {0, 2.5, 10}, {0, 1, 0}, {0, 1, 0}, 50,
	  {0.4, 0.4, 0.4}, {l1, l2})
