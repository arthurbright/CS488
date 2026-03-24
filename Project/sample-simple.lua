-- test for hierarchical ray-tracers.
-- Thomas Pflaum 1996


-- gold = gr.material({0.9, 0.3, 0.3}, {1, 1, 1}, 100, 0.1, 4, 1.125)
gold = gr.material({0.1, 0.1, 0.6}, {1, 1, 1}, 25)

-- gold = gr.material({1.0, 1.0, 1.0}, {0.8, 0.8, 0.8}, 3)
grass = gr.material({0.1, 0.7, 0.1}, {0.0, 0.0, 0.0}, 0)
blue = gr.material({1.0, 1.0, 1}, {1.0, 1.0, 1.0}, 5, 0.1, 4, 1.125)

scene = gr.node('scene')
-- scene:translate(0, -2, -15)

--- shiny
s = gr.sphere('s')
scene:add_child(s)
s:set_material(blue)
-- s:scale(2.0, 1.0, 1.0);
s:translate(0, 1, 0)


-- CHECKERBOARD FLOOR
-- materials
white = gr.material({1,1,1}, {0.3,0.3,0.3}, 100)
black = gr.material({0.2,0.2,0.2}, {0.3,0.3,0.3}, 100)

board_size = 8
board_scale = 0.25

checkerboard = gr.node('checker')
scene:add_child(checkerboard) 
checkerboard:scale(board_scale, board_scale, board_scale)


plane = gr.mesh( 'plane', 'plane.obj' ) 
checkerboard:add_child(plane) 
plane:set_material(black) 
plane:translate(0, -0.01, 0)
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
background:translate(0, 1, -5)

-- c = gr.cube('c')
-- background:add_child(c)
-- c:set_material(grass)
-- c:rotate('Y', 30)
-- c:translate(1, 0, 0)

-- The lights
l1 = gr.light({200,200,-200}, {0.8, 0.8, 0.8}, {1, 0, 0})
l2 = gr.light({0, 5, -20}, {0.4, 0.4, 0.8}, {1, 0, 0})

gr.render(scene, '../sample-simple.png', 256, 256,
	  {4, 4, -6}, {0, 1, 0}, {0, 1, 0}, 50,
	  {0.4, 0.4, 0.4}, {l1})
