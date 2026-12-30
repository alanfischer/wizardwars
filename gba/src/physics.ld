/* What runs from IWRAM while nothing is drawn (lite-godot's gba.ld): the traces against a map, as lite-godot's own physics.ld
   has, and what else of a tick repays it. All of it is copied there each frame, at 7 cycles a word on a slow cart, and what it
   overlays of the renderer copied back: more of the tick than this (its chains, its doors, how a body slides) costs what it saves. */
*hull_walk.o(.text .text.*)
*(.text.*10lite_levelIN*11trace_solidE*)
*(.text.*4lite9simulatorIN*11trace_solidE*)
*(.text._ZN5goals3all4tickILi2E*)
*(.text._ZN8triggers8touching*)
