-- test for hierarchical ray-tracers.
-- Thomas Pflaum 1996


-- gold = gr.material({0.9, 0.3, 0.3}, {1, 1, 1}, 100, 0.1, 4, 1.125)
gold = gr.material({0.1, 0.1, 0.6}, {1, 1, 1}, 25, 0.0) -- blue
negative = gr.material({0, 0, 0}, {0, 0, 0}, 1)

-- gold = gr.material({1.0, 1.0, 1.0}, {0.8, 0.8, 0.8}, 3)
grass = gr.material({0.1, 0.7, 0.1}, {0.0, 0.0, 0.0}, 0)
blue = gr.material({1.0, 1.0, 1}, {1.0, 1.0, 1.0}, 5, 0.1, 4, 1.125) -- transparent

scene = gr.node('scene')
-- scene:translate(0, -2, -15)

--- spheres
s = gr.sphere('BN')
scene:add_child(s)
s:set_material(negative)
-- s:scale(2.0, 1.0, 1.0);
s:scale(0.8, 100.0, 0.8)
s:rotate('x', 90)
s:translate(0, 0, 1)


s = gr.sphere('B')
scene:add_child(s)
s:set_material(blue)
-- s:rotate('y', 5)
-- s:scale(2.0, 1.0, 1.0);
s:translate(2.2, 0.1, 2)





-- CHECKERBOARD FLOOR
-- materials
white = gr.material({1,1,1}, {0.3,0.3,0.3}, 100)
black = gr.material({0.2,0.2,0.2}, {0.3,0.3,0.3}, 100)

board_size = 8
board_scale = 0.25

-- checkerboard = gr.node('checker')
-- scene:add_child(checkerboard) 
-- checkerboard:scale(board_scale, board_scale, board_scale)

c = gr.cube('BN')
scene:add_child(c)
c:set_material(gold)
c:rotate('Y', 10)
c:scale(2, 2, 2)
c:translate(-1, -1, 0)

-- The lights
l1 = gr.light({200,200,-200}, {0.8, 0.8, 0.8}, {1, 0, 0})
l2 = gr.light({0, 5, -20}, {0.4, 0.4, 0.8}, {1, 0, 0})

dim = 512
gr.render(scene, 'csg3.png', dim, dim,
	  {1, 3, -6}, 
		-- {0, 4, -6},
	  {0, 1, 0}, {0, 1, 0}, 50,
	  {0.4, 0.4, 0.4}, {l1})
